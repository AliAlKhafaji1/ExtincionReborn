#include "ERH2BuildRuntime.h"
#include "ERH2TestSave.h"
#include "Kismet/GameplayStatics.h"
#include "ERH2PhysicalStructure.h"
#include "ERH2InventoryBridge.h"
#include "ERH2WorldQueryBridge.h"
#include "ERInventoryComponent.h"

#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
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
    FClosedDoors CandidateDoors;
    return CommitStagedBuild(Layout,LocalRequest,Inventory->GetItemCount(Wood),Evidence,
        [&](const FOccupancySnapshot& Snapshot)
        {
            if(Snapshot.Foundations.size()+Snapshot.Edges.size()+Snapshot.Roofs.size()>MaxIsolatedSavePieces) return false;
            CandidateDoors=RetainExistingDoors(Snapshot,ClosedDoors);
            FActorSpawnParameters Params;
            Params.Owner=this;
            Params.ObjectFlags|=RF_Transient;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            Staged=World->SpawnActor<AERH2PhysicalStructure>(
                AERH2PhysicalStructure::StaticClass(),FixedGrid,Params);
            return IsValid(Staged) && Staged->StageSnapshot(Snapshot,CandidateDoors);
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
            ClosedDoors.swap(CandidateDoors);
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
    if(!IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        (!IsValid(CurrentStructure) && (Layout.FoundationCount()+Layout.EdgeCount()+Layout.RoofCount()!=0)))
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    FOccupancy Candidate;
    const auto Evidence=ERH2WorldQueryBridge::GatherPlacementEvidence(
        GetWorld(),FixedGrid,LocalRequest,CurrentStructure.Get());
    auto Result=PreparePaidBuild(Layout,LocalRequest,Inventory->GetItemCount(FName(TEXT("Wood"))),Evidence,Candidate);
    if(Result.Status==ETransactionStatus::Success && Candidate.FoundationCount()+Candidate.EdgeCount()+Candidate.RoofCount()>MaxIsolatedSavePieces)
        Result.Status=ETransactionStatus::WorldStageRejected;
    return Result;
}

bool AERH2BuildRuntime::GetSettlementGroups(std::vector<ERBuildingLayout::FSettlementGroup>& Out) const
{
    return IsInGameThread() && ERBuildingLayout::TryAnalyzeSettlement(Layout.Capture(),Out);
}

namespace
{
    bool DoorPanelClear(UWorld* World,const FTransform& Grid,const AActor* Own,const ERBuildingLayout::FBox& Box)
    {
        if(!IsValid(World)) return false;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(ERH2DoorPanel),false);
        if(IsValid(Own)) Params.AddIgnoredActor(Own);
        FCollisionObjectQueryParams Objects;
        for(const auto Channel:{ECC_WorldStatic,ECC_WorldDynamic,ECC_Pawn,ECC_PhysicsBody,ECC_Vehicle,ECC_Destructible})
            Objects.AddObjectTypesToQuery(Channel);
        return !World->OverlapAnyTestByObjectType(Grid.TransformPosition(FVector(Box.X,Box.Y,Box.Z)),
            Grid.GetRotation(),Objects,FCollisionShape::MakeBox(FVector(Box.SizeX/2,Box.SizeY/2,Box.SizeZ/2)),Params);
    }
}

bool AERH2BuildRuntime::TryToggleDoor(const ERBuildingLayout::FBuildRequest& Request)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure)) return false;
    UWorld* World=GetWorld();
    if(!IsValid(World) || !World->IsGameWorld()) return false;
    TGuardValue<bool> Applying(bApplying,true);
    const auto Snapshot=Layout.Capture();
    FClosedDoors Candidate;
    if(!PrepareDoorToggle(Snapshot,ClosedDoors,Request,[&](const FBox& Box)
        {return DoorPanelClear(World,FixedGrid,CurrentStructure.Get(),Box);},Candidate)) return false;
    FActorSpawnParameters Params;
    Params.Owner=this;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Staged=World->SpawnActor<AERH2PhysicalStructure>(AERH2PhysicalStructure::StaticClass(),FixedGrid,Params);
    if(!IsValid(Staged)) return false;
    if(!Staged->StageSnapshot(Snapshot,Candidate))
    {
        Staged->Deactivate();Staged->Destroy();return false;
    }
    auto* Old=CurrentStructure.Get();
    Old->Deactivate();
    ClosedDoors.swap(Candidate);
    CurrentStructure=Staged;
    Staged->PublishStaged();
    Old->Destroy();
    return true;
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
    if(!IsValid(Save) || !Save->Encode(Layout.Capture()) || !Save->EncodeDoors(Layout.Capture(),ClosedDoors)) return false;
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
    FClosedDoors CandidateDoors;
    if(!Save->Decode(Snapshot) || !Save->DecodeDoors(Snapshot,CandidateDoors)) return false;
    std::vector<FBox> Panels;
    if(!TryDoorGeometry(Snapshot,CandidateDoors,Panels)) return false;
    for(const auto& Box:Panels) if(!DoorPanelClear(World,FixedGrid,CurrentStructure.Get(),Box)) return false;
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
    if(!Staged->StageSnapshot(Candidate.Capture(),CandidateDoors))
    {
        Staged->Deactivate();Staged->Destroy();return false;
    }
    auto* Old=CurrentStructure.Get();
    if(IsValid(Old)) Old->Deactivate();
    Layout=std::move(Candidate);
    ClosedDoors.swap(CandidateDoors);
    CurrentStructure=Staged;
    Staged->PublishStaged();
    if(IsValid(Old)) Old->Destroy();
    return true;
}
