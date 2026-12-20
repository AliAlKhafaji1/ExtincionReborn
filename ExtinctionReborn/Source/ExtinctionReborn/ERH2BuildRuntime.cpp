#include "ERH2BuildRuntime.h"
#include "ERH2TestSave.h"
#include "Kismet/GameplayStatics.h"
#include "ERH2PhysicalStructure.h"
#include "ERH2InventoryBridge.h"
#include "ERH2WorldQueryBridge.h"
#include "ERInventoryComponent.h"

#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Misc/GuardValue.h"

AERH2BuildRuntime::AERH2BuildRuntime()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("GridRoot")));
    SetReplicates(false);
    SetActorEnableCollision(false);
}

void AERH2BuildRuntime::BeginPlay()
{
    Super::BeginPlay();
    FixedGrid=GetActorTransform();
}

void AERH2BuildRuntime::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(IsValid(CurrentStructure))
    {
        CurrentStructure->Deactivate();
        CurrentStructure->Destroy();
    }
    CurrentStructure=nullptr;
    Super::EndPlay(EndPlayReason);
}

ERBuildingLayout::FBuildOutcome AERH2BuildRuntime::TryApply(
    const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory)
{
    using namespace ERBuildingLayout;
    UWorld* World=GetWorld();
    if(!IsInGameThread() || !IsValid(World) || !World->IsGameWorld() ||
        !HasActorBegunPlay() || GetNetMode()!=NM_Standalone ||
        !IsValid(Inventory) || Inventory->GetWorld()!=World || bApplying)
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    // Detect an unexpectedly destroyed structure instead of silently reconstructing it.
    if(!IsValid(CurrentStructure) &&
        (Layout.FoundationCount()!=0 || Layout.EdgeCount()!=0 || Layout.RoofCount()!=0))
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    TGuardValue<bool> Applying(bApplying,true);

    // The logical grid controls duplicate/connected positions. Ignore exactly
    // our existing physical representation, not the player or other structures.
    const auto Evidence=ERH2WorldQueryBridge::GatherPlacementEvidence(
        World,FixedGrid,LocalRequest,CurrentStructure.Get());
    const FName Wood(TEXT("Wood"));
    AERH2PhysicalStructure* Staged=nullptr;
    return CommitStagedBuild(Layout,LocalRequest,Inventory->GetItemCount(Wood),Evidence,
        [&](const FOccupancySnapshot& Snapshot)
        {
            FActorSpawnParameters Params;
            Params.Owner=this;
            Params.ObjectFlags|=RF_Transient;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            Staged=World->SpawnActor<AERH2PhysicalStructure>(
                AERH2PhysicalStructure::StaticClass(),FixedGrid,Params);
            return IsValid(Staged) && Staged->StageSnapshot(Snapshot);
        },
        [&]()
        {
            if(IsValid(Staged))
            {
                Staged->Deactivate();
                Staged->Destroy();
            }
            Staged=nullptr;
        },
        [&](int Amount){return ERH2InventoryBridge::TryDebitWood(Inventory,Amount);},
        [&]()
        {
            // No spawning or allocation in this phase. Old geometry stops
            // colliding before the prebuilt candidate is made visible/solid.
            AERH2PhysicalStructure* Old=CurrentStructure.Get();
            if(IsValid(Old)) Old->Deactivate();
            CurrentStructure=Staged;
            Staged->PublishStaged();
            if(IsValid(Old)) Old->Destroy();
        });
}

ERBuildingLayout::FBuildOutcome AERH2BuildRuntime::PreviewApply(
    const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory) const
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone ||
        !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() || bApplying)
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    FOccupancy Candidate;
    const auto Evidence=ERH2WorldQueryBridge::GatherPlacementEvidence(
        GetWorld(),FixedGrid,LocalRequest,CurrentStructure.Get());
    return PreparePaidBuild(Layout,LocalRequest,Inventory->GetItemCount(FName(TEXT("Wood"))),Evidence,Candidate);
}

FString AERH2BuildRuntime::GetIsolatedSlotName() const
{
    if(!bAllowIsolatedTestSaves || TestSlotId.IsEmpty() || TestSlotId.Len()>32) return {};
    for(const TCHAR C:TestSlotId)
        if(!((C>=TEXT('a') && C<=TEXT('z')) || (C>=TEXT('A') && C<=TEXT('Z')) ||
             (C>=TEXT('0') && C<=TEXT('9')) || C==TEXT('_'))) return {};
    return TEXT("ER_H2_Isolated_")+TestSlotId;
}

bool AERH2BuildRuntime::SaveIsolatedTest()
{
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying)
        return false;
    const FString Slot=GetIsolatedSlotName();
    if(Slot.IsEmpty()) return false;
    const FString Map=UGameplayStatics::GetCurrentLevelName(this,true);
    // Never use the main world for test persistence.
    if(!Map.StartsWith(TEXT("ER_H2Test_"))) return false;
    auto* Save=Cast<UERH2TestSave>(UGameplayStatics::CreateSaveGameObject(UERH2TestSave::StaticClass()));
    if(!IsValid(Save) || !Save->Encode(Layout.Capture())) return false;
    Save->MapName=Map;
    Save->Grid=FixedGrid;
    return UGameplayStatics::SaveGameToSlot(Save,Slot,0);
}

bool AERH2BuildRuntime::LoadIsolatedTest()
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying) return false;
    UWorld* World=GetWorld();
    if(!IsValid(World) || !World->IsGameWorld()) return false;
    const FString Slot=GetIsolatedSlotName();
    const FString Map=UGameplayStatics::GetCurrentLevelName(this,true);
    if(Slot.IsEmpty() || !Map.StartsWith(TEXT("ER_H2Test_"))) return false;
    TGuardValue<bool> Applying(bApplying,true);
    auto* Save=Cast<UERH2TestSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
    if(!IsValid(Save) || Save->MapName!=Map || !Save->Grid.Equals(FixedGrid,0.01)) return false;
    FOccupancySnapshot Snapshot;
    if(!Save->Decode(Snapshot)) return false;
    FOccupancy Candidate;
    if(!PrepareIsolatedRestore(Snapshot,[&](const FBuildRequest& R)
        {return ERH2WorldQueryBridge::GatherPlacementEvidence(World,FixedGrid,R,CurrentStructure.Get());},
        Candidate)) return false;
    FActorSpawnParameters Params;
    Params.Owner=this;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Staged=World->SpawnActor<AERH2PhysicalStructure>(
        AERH2PhysicalStructure::StaticClass(),FixedGrid,Params);
    if(!IsValid(Staged)) return false;
    if(!Staged->StageSnapshot(Candidate.Capture()))
    {
        Staged->Deactivate();Staged->Destroy();return false;
    }
    auto* Old=CurrentStructure.Get();
    if(IsValid(Old)) Old->Deactivate();
    Layout=std::move(Candidate);
    CurrentStructure=Staged;
    Staged->PublishStaged();
    if(IsValid(Old)) Old->Destroy();
    return true;
}
