#include "../ERInventoryComponent.h"
#include "../ERCraftingComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERGatheringTest, "ExtinctionReborn.Inventory.Gathering",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERGatheringTest::RunTest(const FString& Parameters)
{
    auto* Bag = NewObject<UERInventoryComponent>();
    Bag->InventorySlots.SetNum(8);
    Bag->HotbarSlots.Init(NAME_None,10);
    auto Gather = [Bag](FName Id, int32 Available = 100)
    {
        return Bag->Harvest(Id, Id.ToString(), 5, Available,100);
    };
    TestEqual(TEXT("Hands"),Gather(TEXT("Wood")),5);
    Bag->AddItem(TEXT("StoneAxe"),TEXT("Stone Axe"),1,1);
    Bag->AssignHotbarItem(0,TEXT("StoneAxe"));
    Bag->SelectHotbarSlot(0);
    TestEqual(TEXT("Mismatch"),Gather(TEXT("Stone")),5);
    TestEqual(TEXT("No wear"),Bag->GetHotbarItem(0).Durability,100);
    TestEqual(TEXT("Node cap"),Gather(TEXT("Wood"),7),7);
    TestEqual(TEXT("Wear"),Bag->GetHotbarItem(0).Durability,96);
    Bag->RepairSelectedTool();
    TestEqual(TEXT("Missing fiber leaves stone"),Bag->GetItemCount(TEXT("Stone")),5);
    Bag->AddItem(TEXT("Fiber"),TEXT("Fiber"),1);
    Bag->RepairSelectedTool();
    TestEqual(TEXT("Repair"),Bag->GetHotbarItem(0).Durability,100);
    TestEqual(TEXT("Cost"),Bag->GetItemCount(TEXT("Stone")),3);
    TestEqual(TEXT("Fiber cost"),Bag->GetItemCount(TEXT("Fiber")),0);
    for (int32 I=0; I<25; ++I)
        TestEqual(TEXT("Boost"),Gather(TEXT("Wood")),10);
    TestEqual(TEXT("Broken fallback"),Gather(TEXT("Wood")),5);
    TestTrue(TEXT("No broken axe retained"),Bag->GetHotbarItemID(0).IsNone() && Bag->GetItemCount("StoneAxe")==0);

    Bag->ClearInventory();
    Bag->InventorySlots.SetNum(2);
    Bag->AddItem(TEXT("StonePickaxe"),TEXT("Stone Pickaxe"),1,1);
    Bag->AssignHotbarItem(1,TEXT("StonePickaxe"));
    Bag->SelectHotbarSlot(1);
    TestEqual(TEXT("Ore"),Gather(TEXT("Metal")),10);
    TestEqual(TEXT("No room"),Gather(TEXT("Stone")),0);
    TestEqual(TEXT("No wear on failed add"),Bag->GetHotbarItem(1).Durability,95);
    Bag->AddItem(TEXT("Metal"),TEXT("Metal"),88);
    TestEqual(TEXT("Partial room"),Gather(TEXT("Metal")),2);
    TestEqual(TEXT("Exactly full"),Bag->GetItemCount(TEXT("Metal")),100);

    // Portable repair station remains compatible with the original inventory rules.
    {
        auto* RepairBag=NewObject<UERInventoryComponent>();
        RepairBag->InventorySlots.SetNum(8);
        RepairBag->HotbarSlots.Init(NAME_None,10);
        RepairBag->AddItem(TEXT("StoneAxe"),TEXT("Stone Axe"),1,1);
        RepairBag->AssignHotbarItem(0,TEXT("StoneAxe"));
        RepairBag->SelectHotbarSlot(0);
        TestTrue(TEXT("Repair test wear"),RepairBag->WearTool(TEXT("StoneAxe"),10));
        RepairBag->AddItem(TEXT("Stone"),TEXT("Stone"),1);
        RepairBag->AddItem(TEXT("Fiber"),TEXT("Fiber"),1);
        RepairBag->RepairSelectedTool();
        TestEqual(TEXT("No station: wear unchanged"),RepairBag->GetHotbarItem(0).Durability,90);
        TestEqual(TEXT("No station: stone unchanged"),RepairBag->GetItemCount(TEXT("Stone")),1);
        TestEqual(TEXT("No station: fiber unchanged"),RepairBag->GetItemCount(TEXT("Fiber")),1);
        RepairBag->AddItem(TEXT("RepairStation"),TEXT("Repair Station"),1,1);
        TestEqual(TEXT("Portable station repair"),RepairBag->RepairSelectedTool(),FString(TEXT("TOOL REPAIRED")));
        TestEqual(TEXT("Station restores tool"),RepairBag->GetHotbarItem(0).Durability,100);
        TestEqual(TEXT("Station consumes one stone"),RepairBag->GetItemCount(TEXT("Stone")),0);
        TestEqual(TEXT("Station consumes one fiber"),RepairBag->GetItemCount(TEXT("Fiber")),0);
    }

    auto* Crafting = NewObject<UERCraftingComponent>();
    Bag->ClearInventory();
    Bag->InventorySlots.SetNum(12);
    Bag->AddItem(TEXT("Wood"),TEXT("Wood"),50);
    Bag->AddItem(TEXT("Stone"),TEXT("Stone"),35);
    Bag->AddItem(TEXT("Fiber"),TEXT("Fiber"),25);
    for (const TCHAR* Id : {TEXT("WoodenPlank"),TEXT("Campfire"),TEXT("StoneAxe"),TEXT("StonePickaxe"),TEXT("Rope")})
    {
        TestTrue(Id,Crafting->CraftItem(FName(Id),Bag));
        TestEqual(Id,Bag->GetItemCount(FName(Id)),1);
    }
    TestEqual(TEXT("Wood after crafting"),Bag->GetItemCount(TEXT("Wood")),0);
    TestEqual(TEXT("Stone after crafting"),Bag->GetItemCount(TEXT("Stone")),5);
    TestEqual(TEXT("Fiber after crafting"),Bag->GetItemCount(TEXT("Fiber")),5);
    TestFalse(TEXT("Reject insufficient supplies"),Crafting->CraftItem(TEXT("Rope"),Bag));
    TestEqual(TEXT("Insufficient supplies unchanged"),Bag->GetItemCount(TEXT("Fiber")),5);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEREquipmentTest, "ExtinctionReborn.Inventory.Equipment",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEREquipmentTest::RunTest(const FString& Parameters)
{
    auto* Bag = NewObject<UERInventoryComponent>();
    auto* Crafting = NewObject<UERCraftingComponent>();
    Bag->InventorySlots.SetNum(3);
    Bag->HotbarSlots.Init(NAME_None,10);
    Bag->AddItem(TEXT("Rope"),TEXT("Rope"),2);
    Bag->AddItem(TEXT("Fiber"),TEXT("Fiber"),15);
    TestTrue(TEXT("Pack recipe"),Crafting->CraftItem(TEXT("WovenPack"),Bag));
    TestTrue(TEXT("Boots recipe"),Crafting->CraftItem(TEXT("TrailBoots"),Bag));
    TestTrue(TEXT("Equip pack"),Bag->ToggleGear(TEXT("WovenPack")));
    TestEqual(TEXT("Capacity"),Bag->InventorySlots.Num(),13);
    TestTrue(TEXT("Equip boots"),Bag->ToggleGear(TEXT("TrailBoots")));
    TestTrue(TEXT("Boots on"),Bag->HasBoots());
    Bag->AddItem(TEXT("StoneAxe"),TEXT("Stone Axe"),1,1);
    Bag->AssignHotbarItem(0,TEXT("StoneAxe"));
    Bag->SelectHotbarSlot(0);
    Bag->Harvest(TEXT("Wood"),TEXT("Wood"),5,100,100);
    Bag->AddItem(TEXT("Fiber"),TEXT("Fiber"),1);
    TestTrue(TEXT("Use extra slots"),Bag->MoveItem(0,12));
    TestFalse(TEXT("Reject if pack won't fit"),Bag->ToggleGear(TEXT("WovenPack")));
    TestTrue(TEXT("Pack retained"),Bag->HasBackpack());
    TestEqual(TEXT("Slots unchanged"),Bag->InventorySlots.Num(),13);
    Bag->RemoveItem(TEXT("Fiber"),1);
    TestTrue(TEXT("Remove pack"),Bag->ToggleGear(TEXT("WovenPack")));
    TestEqual(TEXT("Base capacity"),Bag->InventorySlots.Num(),3);
    TestEqual(TEXT("Returned once"),Bag->GetItemCount(TEXT("WovenPack")),1);
    TestEqual(TEXT("Tool wear retained"),Bag->GetHotbarItem(0).Durability,96);
    TestEqual(TEXT("Wood retained"),Bag->GetItemCount(TEXT("Wood")),10);
    TestFalse(TEXT("Boots need room"),Bag->ToggleGear(TEXT("TrailBoots")));
    Bag->RemoveItem(TEXT("Wood"),10);
    TestTrue(TEXT("Remove boots"),Bag->ToggleGear(TEXT("TrailBoots")));
    TestEqual(TEXT("Boots returned"),Bag->GetItemCount(TEXT("TrailBoots")),1);
    return true;
}
#endif
