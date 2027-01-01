#include "ERInventoryComponent.h"

int32 UERInventoryComponent::SelectedToolSlot() const
{
    const int32 Index=ResolveSlot(ActiveHotbarIndex);
    return Index!=INDEX_NONE && InventorySlots[Index].IsGatheringTool() ? Index : INDEX_NONE;
}

bool UERInventoryComponent::MatchesResource(FName Tool,FName Resource)
{
    static const TSet<FName> Ores={TEXT("Stone"),TEXT("Metal"),TEXT("Iron"),TEXT("Copper"),TEXT("Gold"),
        TEXT("Silver"),TEXT("Crystal"),TEXT("RareMineral"),TEXT("Diamond"),TEXT("Coal")};
    return ((Tool==TEXT("StoneAxe") || Tool==TEXT("MetalAxe")) && Resource==TEXT("Wood")) ||
        ((Tool==TEXT("StonePickaxe") || Tool==TEXT("MetalPickaxe")) && Ores.Contains(Resource)) ||
        (Tool==TEXT("Shovel") && (Resource==TEXT("Clay") || Resource==TEXT("Sand"))) ||
        ((Tool=="FishingRod" || Tool=="FishingNet") && Resource=="Fish") || (Tool=="FishingMagnet" && Resource=="Salvage");
}

int32 UERInventoryComponent::Harvest(FName Resource, const FString& Name, int32 BaseAmount,
    int32 Available, int32 StackLimit)
{
    if (BaseAmount <= 0 || Available <= 0) return 0;
    const int32 Slot = SelectedToolSlot();
    const FName Tool = Slot == INDEX_NONE ? NAME_None : InventorySlots[Slot].ItemID;
    const bool Metal=Tool==TEXT("MetalAxe") || Tool==TEXT("MetalPickaxe");
    const bool Match=MatchesResource(Tool,Resource);
    const bool Boost=Match && InventorySlots[Slot].Durability>0;
    if ((Resource=="Fish" || Resource=="Salvage") && !Boost) return 0;
    if (Resource=="Salvage")
    {
        const int32 Count=AddItem("Iron",TEXT("Iron"),1,50);
        if(Count>0) WearTool(Tool,6);
        return Count;
    }
    const int32 Requested = FMath::Min<int64>(Available,int64(BaseAmount)*(Boost ? (Metal ? 3 : 2) : 1));
    const int32 Added=AddItem(Resource, Name, Requested, StackLimit);
    if (Boost && Added>0) WearTool(Tool,Metal ? 2 : Tool=="StoneAxe"?4:5);
    return Added;
}

FName UERInventoryComponent::RepairMaterial(FName Tool)
{
    if(Tool=="FishingNet") return "Rope";
    return (Tool=="StoneAxe" || Tool=="StonePickaxe") ? FName("Stone") : FName("Metal");
}

int32 UERInventoryComponent::RepairCost() const
{
    return StationAvailable(TEXT("RepairStation")) ? 1 : 2;
}

FString UERInventoryComponent::RepairSelectedTool()
{
    const int32 Slot = SelectedToolSlot();
    if (Slot == INDEX_NONE) return TEXT("SELECT A TOOL FIRST");
    if (InventorySlots[Slot].Durability >= 100) return TEXT("TOOL ALREADY IN PERFECT CONDITION");
    const FName Id=InventorySlots[Slot].ItemID;
    const FName Supply=RepairMaterial(Id);
    const int32 Cost=RepairCost();
    if (!HasItem(Supply,Cost) || !HasItem(TEXT("Fiber"),1))
        return FString::Printf(TEXT("REPAIR NEEDS %d %s AND 1 FIBER"),Cost,*Supply.ToString());
    RemoveItem(Supply,Cost);
    RemoveItem(TEXT("Fiber"),1);
    InventorySlots[Slot].Durability = 100;
    RefreshHotbar();
    return TEXT("TOOL REPAIRED");
}

bool UERInventoryComponent::ToggleGear(FName Gear)
{
    const FName Slot=WearSlot(Gear);
    if (Slot.IsNone()) return false;
    const bool Pack=Slot==TEXT("Back");
    const bool Boots=Slot==TEXT("Feet");
    const FName Current=Pack ? (bBackpack ? FName(bLargePack ? TEXT("ExpeditionPack") : TEXT("WovenPack")) : NAME_None)
        : Boots ? (bBoots ? FName(TEXT("TrailBoots")) : NAME_None) : Clothing.FindRef(Slot);
    if (!Current.IsNone() && Current!=Gear) return false;
    if (Current.IsNone())
    {
        if (!RemoveItem(Gear,1)) return false;
        if (Pack)
        {
            bLargePack=Gear==TEXT("ExpeditionPack");
            bBackpack=true;
            InventorySlots.AddDefaulted(PackSlots());
        }
        else if (Boots) bBoots=true;
        else Clothing.Add(Slot,Gear);
    }
    else
    {
        const int32 Capacity=InventorySlots.Num()-(Pack ? PackSlots() : 0);
        if (WeightGrams()+int64(FERInventoryItem::Grams(Gear))>(Pack ? 60000 : CapacityGrams()) ||
            Capacity<=0 || InventorySlots.Num()-GetFreeSlots()>=Capacity) return false;
        if (Pack)
        {
            for (int32 I=Capacity; I<InventorySlots.Num(); ++I)
            {
                if (InventorySlots[I].IsEmpty()) continue;
                const int32 Empty=InventorySlots.IndexOfByPredicate([](const FERInventoryItem& V){return V.IsEmpty();});
                Swap(InventorySlots[I],InventorySlots[Empty]);
            }
            InventorySlots.SetNum(Capacity);
            bBackpack=false;
            bLargePack=false;
        }
        else if (Boots) bBoots=false;
        else Clothing.Remove(Slot);
        AddItem(Gear,Gear.ToString(),1,1);
    }
    InventorySize=InventorySlots.Num();
    return true;
}
