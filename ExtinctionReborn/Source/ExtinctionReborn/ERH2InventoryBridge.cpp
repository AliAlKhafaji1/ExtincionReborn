#include "ERH2InventoryBridge.h"
#include "ERInventoryComponent.h"
#include "CoreMinimal.h"

namespace
{
bool TryDebitItem(UERInventoryComponent* Inventory,FName Item,int Amount)
{
    if (!IsInGameThread() || !IsValid(Inventory) || Amount<=0) return false;
    if (!Inventory->HasItem(Item,Amount)) return false;
    const auto Slots=Inventory->InventorySlots;
    const auto Hotbar=Inventory->HotbarSlots;
    const auto Instances=Inventory->BarInstances;
    const int32 Active=Inventory->ActiveHotbarIndex;
    const int32 Before=Inventory->GetItemCount(Item);
    if (Inventory->RemoveItem(Item,Amount) && Inventory->GetItemCount(Item)==Before-Amount)
        return true;
    Inventory->InventorySlots=Slots;
    Inventory->HotbarSlots=Hotbar;
    Inventory->BarInstances=Instances;
    Inventory->ActiveHotbarIndex=Active;
    return false;
}

}

bool ERH2InventoryBridge::TryDebitWood(UERInventoryComponent* Inventory,int Amount)
{
    return TryDebitItem(Inventory,FName(TEXT("Wood")),Amount);
}

bool ERH2InventoryBridge::TryDebitUpgrade(UERInventoryComponent* Inventory,ERBuildingLayout::EBuildTier Resource,int Amount)
{
    using namespace ERBuildingLayout;
    if(Resource==EBuildTier::Stone) return TryDebitItem(Inventory,FName(TEXT("Stone")),Amount);
    if(Resource==EBuildTier::Metal) return TryDebitItem(Inventory,FName(TEXT("Metal")),Amount);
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

bool ERH2InventoryBridge::TryTransferStorage(UERInventoryComponent* Inventory,
    ERBuildingLayout::EStoredResource Resource,int Amount,bool Deposit)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !IsValid(Inventory) || Amount<=0 || Amount>ChestCapacity) return false;
    FName Id;
    switch(Resource)
    {
    case EStoredResource::Wood: Id=FName(TEXT("Wood"));break;
    case EStoredResource::Stone: Id=FName(TEXT("Stone"));break;
    case EStoredResource::Metal: Id=FName(TEXT("Metal"));break;
    default: return false;
    }
    if(Deposit) return TryDebitItem(Inventory,Id,Amount);
    const auto Slots=Inventory->InventorySlots;
    const auto Hotbar=Inventory->HotbarSlots;
    const auto Instances=Inventory->BarInstances;
    const int32 Active=Inventory->ActiveHotbarIndex;
    const int32 Before=Inventory->GetItemCount(Id);
    if(Inventory->AddItem(Id,Id.ToString(),Amount,100)==Amount &&
        Inventory->GetItemCount(Id)==Before+Amount) return true;
    Inventory->InventorySlots=Slots;
    Inventory->HotbarSlots=Hotbar;
    Inventory->BarInstances=Instances;
    Inventory->ActiveHotbarIndex=Active;
    return false;
}
