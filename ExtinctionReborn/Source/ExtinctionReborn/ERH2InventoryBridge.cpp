#include "ERH2InventoryBridge.h"
#include "ERInventoryComponent.h"
#include "CoreMinimal.h"

bool ERH2InventoryBridge::TryDebitWood(UERInventoryComponent* Inventory,int Amount)
{
    if (!IsInGameThread() || !IsValid(Inventory) || Amount<=0) return false;
    const FName Wood(TEXT("Wood"));
    if (!Inventory->HasItem(Wood,Amount)) return false;
    const auto Slots=Inventory->InventorySlots;
    const auto Hotbar=Inventory->HotbarSlots;
    const auto Instances=Inventory->BarInstances;
    const int32 Active=Inventory->ActiveHotbarIndex;
    const int32 Before=Inventory->GetItemCount(Wood);
    if (Inventory->RemoveItem(Wood,Amount) && Inventory->GetItemCount(Wood)==Before-Amount)
        return true;
    Inventory->InventorySlots=Slots;
    Inventory->HotbarSlots=Hotbar;
    Inventory->BarInstances=Instances;
    Inventory->ActiveHotbarIndex=Active;
    return false;
}

ERBuildingLayout::FBuildOutcome ERH2InventoryBridge::TryCommitLogicalBuild(
    ERBuildingLayout::FOccupancy& Layout,
    const ERBuildingLayout::FBuildRequest& Request,
    const ERBuildingLayout::FBuildEvidence& FreshEvidence,
    UERInventoryComponent* Inventory)
{
    using namespace ERBuildingLayout;
    if (!IsInGameThread() || !IsValid(Inventory))
        return {ETransactionStatus::PaymentRejected,EBuildStatus::Invalid,0};
    const FName Wood(TEXT("Wood"));
    return CommitPaidBuild(Layout,Request,Inventory->GetItemCount(Wood),FreshEvidence,
        [&](int Amount){return TryDebitWood(Inventory,Amount);});
}
