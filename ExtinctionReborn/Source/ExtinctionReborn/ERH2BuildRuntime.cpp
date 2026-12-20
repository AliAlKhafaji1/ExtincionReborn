#include "ERH2BuildRuntime.h"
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
