#include "../ERInventoryComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERSpoilageTest, "ExtinctionReborn.Inventory.Spoilage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERSpoilageTest::RunTest(const FString& Parameters)
{
    auto* Bag = NewObject<UERInventoryComponent>();
    Bag->InventorySlots.SetNum(4);
    Bag->HotbarSlots.Init(NAME_None, 10);
    const FName Berries(TEXT("Berries"));

    Bag->AddItem(Berries, TEXT("Berries"), 10, 50);
    Bag->InventorySlots[0].Spoilage = 40.0f;
    Bag->AddItem(Berries, TEXT("Berries"), 10, 50);
    TestEqual(TEXT("Ages merge"), Bag->InventorySlots[0].Quantity, 20);
    TestEqual(TEXT("Weighted spoilage"), Bag->InventorySlots[0].Spoilage, 20.0f);

    Bag->InventorySlots[0].Spoilage = 100.0f;
    Bag->AddItem(Berries, TEXT("Berries"), 5, 50);
    TestEqual(TEXT("Spoiled stays apart"), Bag->InventorySlots[1].Quantity, 5);
    TestEqual(TEXT("Usable count"), Bag->GetUsableCount(Berries), 5);
    TestFalse(TEXT("Spoiled not available"), Bag->RemoveItem(Berries, 6));

    Bag->AssignHotbarItem(0, Berries);
    TestFalse(TEXT("Hotbar skips spoiled"), Bag->GetHotbarItem(0).IsSpoiled());
    TestTrue(TEXT("Use fresh"), Bag->RemoveItem(Berries, 2));
    TestEqual(TEXT("Spoiled untouched"), Bag->InventorySlots[0].Quantity, 20);
    TestEqual(TEXT("Fresh used"), Bag->InventorySlots[1].Quantity, 3);
    return true;
}
#endif
