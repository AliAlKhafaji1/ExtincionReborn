
#include "ERInventoryComponent.h"
#include "ERSurvivalComponent.h"
#include "GameFramework/Actor.h"

namespace
{
    bool CanStackItems(
        const FERInventoryItem& A,
        const FERInventoryItem& B)
    {
        return !A.IsEmpty()
            && !B.IsEmpty()
            && !A.Instance.IsValid()
            && !B.Instance.IsValid()
            && A.MaxStack > 1
            && A.MaxStack == B.MaxStack
            && A.ItemID == B.ItemID
            && A.ItemName == B.ItemName
            && A.Durability == B.Durability
            && A.MaxDurability == B.MaxDurability
            && A.Quality == B.Quality
            && A.Rarity == B.Rarity
            && A.Level == B.Level
            && A.UpgradeLevel == B.UpgradeLevel
            && A.RepairCount == B.RepairCount
            && A.TradeValue == B.TradeValue
            && A.Spoilage == B.Spoilage
            && A.ShelfLifeSeconds == B.ShelfLifeSeconds
            && A.ColdResistance == B.ColdResistance
            && A.WaterResistance == B.WaterResistance
            && A.CustomName == B.CustomName;
    }
}

// ====================================
// INITIALIZATION
// ====================================

UERInventoryComponent::UERInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 1.0f;
}

void UERInventoryComponent::BeginPlay()
{
    Super::BeginPlay();

    InitializeInventory();
    InitializeHotbar();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Inventory and Hotbar initialized")
    );
}

void UERInventoryComponent::InitializeInventory()
{
    InventorySize = FMath::Max(1, InventorySize);

    InventorySlots.SetNum(InventorySize);
}

void UERInventoryComponent::InitializeHotbar()
{
    HotbarSlots.Init(NAME_None, 10);
    BarInstances.Init(FGuid(), 10);

    ActiveHotbarIndex = INDEX_NONE;
}

// ====================================
// ADD ITEM
// ====================================

int32 UERInventoryComponent::AddItem(
    FName ItemID,
    const FString& ItemName,
    int32 Quantity,
    int32 MaxStack)
{
    if (ItemID.IsNone() || Quantity <= 0)
    {
        return 0;
    }

    MaxStack = FMath::Max(1, MaxStack);

    const bool bTool =
        FERInventoryItem::IsTool(ItemID);

    const bool bEquipment =
        bTool || !WearSlot(ItemID).IsNone();

    const int32 UnitGrams =
        FMath::Max(1, FERInventoryItem::Grams(ItemID));

    Quantity = FMath::Min(
        Quantity,
        FMath::Max(0, CapacityGrams() - WeightGrams())
        / UnitGrams
    );

    if (Quantity <= 0)
    {
        return 0;
    }

    if (bEquipment)
    {
        MaxStack = 1;
    }

    FERInventoryItem NewItem;

    NewItem.ItemID = ItemID;
    NewItem.ItemName = ItemName;
    NewItem.Quantity = 1;
    NewItem.MaxStack = MaxStack;

    NewItem.MaxDurability = bEquipment ? 100 : 0;
    NewItem.Durability = NewItem.MaxDurability;

    NewItem.Quality = 100;
    NewItem.Rarity = 0;
    NewItem.Level = 1;
    NewItem.UpgradeLevel = 0;
    NewItem.RepairCount = 0;
    NewItem.TradeValue = 0;
    NewItem.Spoilage = 0.0f;
    // Game balance defaults, measured in active game seconds.
    NewItem.ShelfLifeSeconds = ItemID == TEXT("Berries") ? 1800.0f
        : ItemID == TEXT("CookedFish") ? 3600.0f
        : ItemID == TEXT("RoastedBerries") ? 5400.0f : 0.0f;
    NewItem.ColdResistance = 0.0f;
    NewItem.WaterResistance = 0.0f;
    NewItem.CustomName.Reset();

    int32 Remaining = Quantity;

    // FILL EXISTING STACKS

    for (FERInventoryItem& Item : InventorySlots)
    {
        if (Remaining <= 0)
        {
            break;
        }

        if (bEquipment || !CanStackItems(Item, NewItem))
        {
            continue;
        }

        const int32 AvailableSpace =
            FMath::Max(
                0,
                Item.MaxStack - Item.Quantity
            );

        const int32 AmountToAdd =
            FMath::Min(
                AvailableSpace,
                Remaining
            );

        Item.Quantity += AmountToAdd;

        Remaining -= AmountToAdd;
    }

    // FILL EMPTY SLOTS

    for (FERInventoryItem& Item : InventorySlots)
    {
        if (Remaining <= 0)
        {
            break;
        }

        if (!Item.IsEmpty())
        {
            continue;
        }

        const int32 AmountToAdd =
            FMath::Min(
                MaxStack,
                Remaining
            );

        Item = NewItem;

        Item.Quantity = AmountToAdd;

        Item.Instance = bEquipment
            ? FGuid::NewGuid()
            : FGuid();

        Remaining -= AmountToAdd;
    }

    RefreshHotbar();

    return Quantity - Remaining;
}

// ====================================
// REMOVE ITEM
// ====================================

bool UERInventoryComponent::RemoveItem(
    FName ItemID,
    int32 Quantity)
{
    if (Quantity <= 0 ||
        !HasItem(ItemID, Quantity))
    {
        return false;
    }

    if (StationLocked(ItemID) &&
        GetItemCount(ItemID) <= Quantity)
    {
        return false;
    }

    int32 Remaining = Quantity;

    for (FERInventoryItem& Item : InventorySlots)
    {
        if (Remaining <= 0)
        {
            break;
        }

        if (Item.IsEmpty() ||
            Item.ItemID != ItemID)
        {
            continue;
        }

        const int32 AmountToRemove =
            FMath::Min(
                Item.Quantity,
                Remaining
            );

        Item.Quantity -= AmountToRemove;

        Remaining -= AmountToRemove;

        if (Item.Quantity <= 0)
        {
            Item = FERInventoryItem();
        }
    }

    RefreshHotbar();

    return Remaining == 0;
}

// ====================================
// ITEM INFORMATION
// ====================================

bool UERInventoryComponent::HasItem(
    FName ItemID,
    int32 Quantity) const
{
    return !ItemID.IsNone() &&
        Quantity > 0 &&
        GetItemCount(ItemID) >= Quantity;
}

int32 UERInventoryComponent::GetItemCount(
    FName ItemID) const
{
    int32 Total = 0;

    if (ItemID.IsNone())
    {
        return Total;
    }

    for (const FERInventoryItem& Item : InventorySlots)
    {
        if (!Item.IsEmpty() &&
            Item.ItemID == ItemID)
        {
            Total += Item.Quantity;
        }
    }

    return Total;
}

int32 UERInventoryComponent::GetFreeSlots() const
{
    int32 FreeSlots = 0;

    for (const FERInventoryItem& Item : InventorySlots)
    {
        if (Item.IsEmpty())
        {
            FreeSlots++;
        }
    }

    return FreeSlots;
}

bool UERInventoryComponent::IsInventoryFull() const
{
    return GetFreeSlots() == 0;
}

// ====================================
// MOVE / SWAP / STACK
// ====================================

bool UERInventoryComponent::MoveItem(
    int32 FromIndex,
    int32 ToIndex)
{
    if (!InventorySlots.IsValidIndex(FromIndex) ||
        !InventorySlots.IsValidIndex(ToIndex) ||
        FromIndex == ToIndex)
    {
        return false;
    }

    FERInventoryItem& SourceItem =
        InventorySlots[FromIndex];

    FERInventoryItem& TargetItem =
        InventorySlots[ToIndex];

    if (SourceItem.IsEmpty())
    {
        return false;
    }

    // MOVE TO EMPTY SLOT

    if (TargetItem.IsEmpty())
    {
        TargetItem = SourceItem;

        SourceItem = FERInventoryItem();

        RefreshHotbar();

        return true;
    }

    // MERGE COMPATIBLE ITEMS

    if (CanStackItems(SourceItem, TargetItem))
    {
        const int32 AvailableSpace =
            FMath::Max(
                0,
                TargetItem.MaxStack -
                TargetItem.Quantity
            );

        const int32 AmountToMove =
            FMath::Min(
                AvailableSpace,
                SourceItem.Quantity
            );

        if (AmountToMove <= 0)
        {
            return false;
        }

        TargetItem.Quantity += AmountToMove;

        SourceItem.Quantity -= AmountToMove;

        if (SourceItem.Quantity <= 0)
        {
            SourceItem = FERInventoryItem();
        }

        RefreshHotbar();

        return true;
    }

    // SWAP DIFFERENT ITEMS

    Swap(SourceItem, TargetItem);

    RefreshHotbar();

    return true;
}

// ====================================
// CLEAR INVENTORY
// ====================================

bool UERInventoryComponent::ClearSlot(
    int32 SlotIndex)
{
    if (!InventorySlots.IsValidIndex(SlotIndex))
    {
        return false;
    }

    InventorySlots[SlotIndex] =
        FERInventoryItem();

    RefreshHotbar();

    return true;
}

void UERInventoryComponent::ClearInventory()
{
    for (FERInventoryItem& Item : InventorySlots)
    {
        Item = FERInventoryItem();
    }

    RefreshHotbar();
}

// ====================================
// INVENTORY OPEN / CLOSE
// ====================================

void UERInventoryComponent::ToggleInventory()
{
    bInventoryOpen = !bInventoryOpen;
}

bool UERInventoryComponent::IsInventoryOpen() const
{
    return bInventoryOpen;
}

// ====================================
// ASSIGN HOTBAR ITEM
// ====================================

bool UERInventoryComponent::AssignHotbarItem(
    int32 HotbarIndex,
    FName ItemID)
{
    if (!HotbarSlots.IsValidIndex(HotbarIndex) || ItemID.IsNone()) return false;
    for (int32 I = 0; I < InventorySlots.Num(); ++I)
    {
        if (!InventorySlots[I].IsEmpty() && InventorySlots[I].ItemID == ItemID)
            return AssignInventorySlotToHotbar(I, HotbarIndex);
    }
    return false;
}

// ====================================
// ASSIGN FROM INVENTORY
// ====================================

bool UERInventoryComponent::AssignInventorySlotToHotbar(
    int32 InventoryIndex,
    int32 HotbarIndex)
{
    if (!InventorySlots.IsValidIndex(InventoryIndex) || !HotbarSlots.IsValidIndex(HotbarIndex)) return false;
    FERInventoryItem& Item = InventorySlots[InventoryIndex];
    if (Item.IsEmpty()) return false;
    BarInstances.SetNum(HotbarSlots.Num());
    if (!Item.Instance.IsValid() && (Item.IsGatheringTool() || !WearSlot(Item.ItemID).IsNone()))
        Item.Instance = FGuid::NewGuid();
    for (int32 I = 0; I < HotbarSlots.Num(); ++I)
    {
        if (I == HotbarIndex) continue;
        if (Item.Instance.IsValid() ? BarInstances[I] == Item.Instance
            : (!BarInstances[I].IsValid() && HotbarSlots[I] == Item.ItemID))
            ClearHotbarSlot(I);
    }
    HotbarSlots[HotbarIndex] = Item.ItemID;
    BarInstances[HotbarIndex] = Item.Instance;
    return true;
}

// ====================================
// CLEAR HOTBAR SLOT
// ====================================

bool UERInventoryComponent::ClearHotbarSlot(
    int32 HotbarIndex)
{
    if (!HotbarSlots.IsValidIndex(HotbarIndex))
    {
        return false;
    }

    HotbarSlots[HotbarIndex] = NAME_None;

    if (BarInstances.IsValidIndex(HotbarIndex))
    {
        BarInstances[HotbarIndex].Invalidate();
    }

    if (ActiveHotbarIndex == HotbarIndex)
    {
        ActiveHotbarIndex = INDEX_NONE;
    }

    return true;
}

// ====================================
// MOVE HOTBAR ITEM
// ====================================

bool UERInventoryComponent::MoveHotbarItem(
    int32 FromIndex,
    int32 ToIndex)
{
    if (!HotbarSlots.IsValidIndex(FromIndex) ||
        !HotbarSlots.IsValidIndex(ToIndex) ||
        FromIndex == ToIndex ||
        HotbarSlots[FromIndex].IsNone())
    {
        return false;
    }

    BarInstances.SetNum(HotbarSlots.Num());

    Swap(
        BarInstances[FromIndex],
        BarInstances[ToIndex]
    );

    Swap(
        HotbarSlots[FromIndex],
        HotbarSlots[ToIndex]
    );

    if (ActiveHotbarIndex == FromIndex)
    {
        ActiveHotbarIndex = ToIndex;
    }
    else if (ActiveHotbarIndex == ToIndex)
    {
        ActiveHotbarIndex = FromIndex;
    }

    return true;
}

// ====================================
// SELECT HOTBAR SLOT
// ====================================

bool UERInventoryComponent::SelectHotbarSlot(
    int32 HotbarIndex)
{
    if (!HotbarSlots.IsValidIndex(HotbarIndex))
    {
        return false;
    }

    ActiveHotbarIndex = HotbarIndex;

    return true;
}

// ====================================
// GET HOTBAR ITEM ID
// ====================================

FName UERInventoryComponent::GetHotbarItemID(
    int32 HotbarIndex) const
{
    if (!HotbarSlots.IsValidIndex(HotbarIndex))
    {
        return NAME_None;
    }

    return HotbarSlots[HotbarIndex];
}

// ====================================
// GET HOTBAR ITEM DATA
// ====================================

FERInventoryItem UERInventoryComponent::GetHotbarItem(
    int32 HotbarIndex) const
{
    const FName ItemID = GetHotbarItemID(HotbarIndex);
    if (ItemID.IsNone()) return FERInventoryItem();
    if (BarInstances.IsValidIndex(HotbarIndex) && BarInstances[HotbarIndex].IsValid())
    {
        for (const FERInventoryItem& Item : InventorySlots)
            if (!Item.IsEmpty() && Item.ItemID == ItemID && Item.Instance == BarInstances[HotbarIndex]) return Item;
        return FERInventoryItem();
    }
    for (const FERInventoryItem& Item : InventorySlots)
    {
        if (!Item.IsEmpty() && Item.ItemID == ItemID)
        {
            FERInventoryItem Result = Item;
            if (!Item.Instance.IsValid() && !Item.IsPerishable()) Result.Quantity = GetItemCount(ItemID);
            return Result;
        }
    }
    return FERInventoryItem();
}

int32 UERInventoryComponent::GetHotbarItemCount(
    int32 HotbarIndex) const
{
    return GetHotbarItem(HotbarIndex).Quantity;
}

// ====================================
// USE HOTBAR ITEM
// ====================================

bool UERInventoryComponent::UseHotbarSlot(
    int32 HotbarIndex)
{
    if (!SelectHotbarSlot(HotbarIndex))
    {
        return false;
    }

    const FName ItemID =
        GetHotbarItemID(HotbarIndex);

    if (ItemID.IsNone() ||
        !HasItem(ItemID))
    {
        return false;
    }

    AActor* OwnerActor = GetOwner();

    if (!OwnerActor)
    {
        return false;
    }

    UERSurvivalComponent* Survival =
        OwnerActor->FindComponentByClass<
        UERSurvivalComponent>();

    if (!Survival || !Survival->IsAlive())
    {
        return false;
    }

    // EQUIP CLOTHING

    if (!WearSlot(ItemID).IsNone())
    {
        return ToggleGear(ItemID);
    }

    // EAT FOOD

    if (ItemID == TEXT("Berries") ||
        ItemID == TEXT("CookedFish") ||
        ItemID == TEXT("RoastedBerries"))
    {
        if (Survival->Hunger >= 100.0f || GetHotbarItem(HotbarIndex).IsSpoiled())
        {
            return false;
        }

        if (RemoveItem(ItemID, 1))
        {
            Survival->Eat(
                ItemID == TEXT("CookedFish")
                ? 40.f
                : ItemID == TEXT("RoastedBerries")
                ? 30.f
                : 10.f
            );

            UE_LOG(
                LogTemp,
                Log,
                TEXT("ER Survival: Berries consumed")
            );

            return true;
        }
    }

    // DRINK WATER

    else if (ItemID == FName(TEXT("Water")))
    {
        if (Survival->Thirst >= 100.0f)
        {
            return false;
        }

        if (RemoveItem(ItemID, 1))
        {
            Survival->Drink(25.0f);

            UE_LOG(
                LogTemp,
                Log,
                TEXT("ER Survival: Water consumed")
            );

            return true;
        }
    }

    // OTHER RESOURCES

    else
    {
        UE_LOG(
            LogTemp,
            Log,
            TEXT("ER Hotbar selected: %s"),
            *ItemID.ToString()
        );

        return true;
    }

    return false;
}

// ====================================
// AUTOMATIC HOTBAR REFRESH
// ====================================

void UERInventoryComponent::RefreshHotbar()
{
    for (int32 Index = 0;
        Index < HotbarSlots.Num();
        Index++)
    {
        const FName ItemID =
            HotbarSlots[Index];

        if (!ItemID.IsNone() &&
            GetHotbarItem(Index).IsEmpty())
        {
            ClearHotbarSlot(Index);
        }
    }
}


void UERInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    if (DeltaTime <= 0.0f) return;
    auto AgeItem = [DeltaTime](FERInventoryItem& Item)
    {
        if (!Item.IsEmpty() && Item.IsPerishable())
            Item.Spoilage = FMath::Clamp(Item.Spoilage + 100.0f * DeltaTime / Item.ShelfLifeSeconds, 0.0f, 100.0f);
    };
    for (FERInventoryItem& Item : InventorySlots) AgeItem(Item);
    for (FERInventoryItem& Item : Stored) AgeItem(Item);
    for (FERPlacedChest& Chest : Chests)
        for (FERInventoryItem& Item : Chest.Items) AgeItem(Item);
    for (FERGroundStack& Stack : Ground) AgeItem(Stack.Item);
}
