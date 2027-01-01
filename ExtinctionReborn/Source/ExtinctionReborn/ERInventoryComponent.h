
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ERInventoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FERInventoryItem
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "ER|Item")
    FName ItemID = NAME_None;

    UPROPERTY(EditAnywhere, Category = "ER|Item")
    FString ItemName;

    UPROPERTY(EditAnywhere, Category = "ER|Item")
    int32 Quantity = 0;

    UPROPERTY(EditAnywhere, Category = "ER|Item")
    int32 MaxStack = 100;

    UPROPERTY(VisibleAnywhere, Category = "ER|Item")
    int32 Durability = 0;

    UPROPERTY()
    FGuid Instance;

    UPROPERTY() int32 MaxDurability = 0;
    UPROPERTY() int32 Quality = 100;
    UPROPERTY() int32 Rarity = 0;
    UPROPERTY() int32 Level = 1;
    UPROPERTY() int32 UpgradeLevel = 0;
    UPROPERTY() int32 RepairCount = 0;
    UPROPERTY() int32 TradeValue = 0;
    UPROPERTY() float Spoilage = 0.f;
    UPROPERTY() float ShelfLifeSeconds = 0.f;
    UPROPERTY() float ColdResistance = 0.f;
    UPROPERTY() float WaterResistance = 0.f;
    UPROPERTY() FString CustomName;

    static bool IsTool(FName Id);
    bool IsGatheringTool() const { return IsTool(ItemID); }
    static int32 Grams(FName Id);
    int32 WearPercent64() const
    {
        if (!IsGatheringTool() || IsEmpty()) return -1;
        return FMath::Clamp(FMath::CeilToInt(100.f*Durability/(MaxDurability>0?MaxDurability:100)),0,100);
    }
    static FLinearColor WearTint64(float Remaining)
    {
        return Remaining<=.2f ? FLinearColor(1.f,.045f,.012f) :
            Remaining<=.5f ? FLinearColor(1.f,.61f,.01f) : FLinearColor(.29f,.92f,.025f);
    }

    bool IsEmpty() const
    {
        return ItemID.IsNone() || Quantity <= 0;
    }
};

USTRUCT()
struct FERGroundStack
{
    GENERATED_BODY()
    UPROPERTY() FERInventoryItem Item;
    UPROPERTY() FVector Location=FVector::ZeroVector;
};

USTRUCT()
struct FERPlacedChest
{
    GENERATED_BODY()
    UPROPERTY() FGuid Id;
    UPROPERTY() FVector Location=FVector::ZeroVector;
    UPROPERTY() float Yaw=0.f;
    UPROPERTY() TArray<FERInventoryItem> Items;
    TWeakObjectPtr<AActor> Actor;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class EXTINCTIONREBORN_API UERInventoryComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:

    UERInventoryComponent();

    // INVENTORY

    UPROPERTY(EditAnywhere, Category = "ER|Inventory")
    int32 InventorySize = 30;

    UPROPERTY(VisibleAnywhere, Category = "ER|Inventory")
    TArray<FERInventoryItem> InventorySlots;

    int32 AddItem(
        FName ItemID,
        const FString& ItemName,
        int32 Quantity,
        int32 MaxStack = 100
    );

    bool RemoveItem(
        FName ItemID,
        int32 Quantity
    );

    bool HasItem(
        FName ItemID,
        int32 Quantity = 1
    ) const;

    int32 GetItemCount(FName ItemID) const;

    int32 GetFreeSlots() const;

    bool IsInventoryFull() const;

    bool MoveItem(
        int32 FromIndex,
        int32 ToIndex
    );

    bool ClearSlot(int32 SlotIndex);

    void ClearInventory();

    void ToggleInventory();

    bool IsInventoryOpen() const;

    // HOTBAR

    UPROPERTY(VisibleAnywhere, Category = "ER|Hotbar")
    TArray<FName> HotbarSlots;

    UPROPERTY(VisibleAnywhere, Category = "ER|Hotbar")
    int32 ActiveHotbarIndex = INDEX_NONE;

    bool AssignHotbarItem(
        int32 HotbarIndex,
        FName ItemID
    );

    bool AssignInventorySlotToHotbar(
        int32 InventoryIndex,
        int32 HotbarIndex
    );

    bool ClearHotbarSlot(int32 HotbarIndex);

    bool MoveHotbarItem(
        int32 FromIndex,
        int32 ToIndex
    );

    bool SelectHotbarSlot(int32 HotbarIndex);

    FName GetHotbarItemID(int32 HotbarIndex) const;

    FERInventoryItem GetHotbarItem(
        int32 HotbarIndex
    ) const;

    int32 GetHotbarItemCount(
        int32 HotbarIndex
    ) const;

    bool UseHotbarSlot(int32 HotbarIndex);

    void RefreshHotbar();

    UPROPERTY()
    TArray<FGuid> BarInstances;
    UPROPERTY() TArray<FERInventoryItem> Stored;
    UPROPERTY() TArray<FERPlacedChest> Chests;
    int32 OpenChest=INDEX_NONE;
    int32 StorageIndex=INDEX_NONE;
    int32 AimChest() const;
    TArray<FERInventoryItem>* Storage();
    bool StageChests(TArray<FERPlacedChest>& Records);
    void ClearChests();
    void CycleStorage();
    UPROPERTY() TArray<FERGroundStack> Ground;
    bool DropStack(int32 Index);
    bool PickUpNearby();
    int32 NearbyIndex() const;
    bool StoreStack(int32 Index);
    bool WithdrawLast(FString* Error=nullptr);
    int32 ResolveSlot(int32 Index) const;
    int32 WeightGrams() const;
    int32 CapacityGrams() const { return 60000 + PackSlots()*1500; }
    int32 PackSlots() const { return !bBackpack ? 0 : (bLargePack ? 20 : 10); }
    bool SplitStack(int32 Index, int32 Amount);
    void SortItems(int32 Mode);
    TArray<int32> FindItems(const FString& Search, FName Category) const;
    TMap<FName,TWeakObjectPtr<AActor>> Deployed;
    bool StationAvailable(FName Id) const;
    bool StageStations(const TMap<FName,FTransform>& Poses,TMap<FName,TWeakObjectPtr<AActor>>& Pending);
    void PackStations();
    float CampfireWarmth() const;
    bool StationLocked(FName Id) const { return Deployed.FindRef(Id).IsValid(); }
    static FName CategoryOf(FName Id);
    UPROPERTY() bool bLargePack = false;
    UPROPERTY() TMap<FName,FName> Clothing;
    static FName WearSlot(FName Id);
    int32 ColdProtection() const;
    int32 RainProtection() const;
    bool WearTool(FName Expected, int32 Loss);
    static bool MatchesResource(FName Tool,FName Resource);
    int32 Harvest(FName Resource, const FString& Name, int32 BaseAmount, int32 Available, int32 StackLimit);
    static FName RepairMaterial(FName Tool);
    int32 RepairCost() const;
    FString RepairSelectedTool();

    bool ToggleGear(FName Gear);
    void RestoreGear(bool bHasPack, bool bHasBoots) { bBackpack = bHasPack; bBoots = bHasBoots; }
    bool HasBackpack() const { return bBackpack; }
    bool HasBoots() const { return bBoots; }

protected:

    virtual void BeginPlay() override;

private:

    bool bInventoryOpen = false;

    int32 SelectedToolSlot() const;

    UPROPERTY()
    bool bBackpack = false;

    UPROPERTY()
    bool bBoots = false;

    void InitializeInventory();

    void InitializeHotbar();
};
