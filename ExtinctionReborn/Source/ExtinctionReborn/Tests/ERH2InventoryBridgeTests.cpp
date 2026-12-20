#include "../ERH2InventoryBridge.h"
#include "../ERInventoryComponent.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERH2InventoryBridgeRules,"ExtinctionReborn.H2.InventoryBridge",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERH2InventoryBridgeRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    UERInventoryComponent* Inventory=NewObject<UERInventoryComponent>();
    if (!TestNotNull(TEXT("inventory"),Inventory)) return false;
    Inventory->InventorySlots.SetNum(2);
    const FName Wood(TEXT("Wood"));
    for (auto& Slot : Inventory->InventorySlots)
    {
        Slot.ItemID=Wood;
        Slot.ItemName=TEXT("Wood");
        Slot.Quantity=4;
    }
    FOccupancy Layout;
    FBuildRequest Request{EBuildPart::Foundation,EBuildAction::Place,{0,0,160},{0,0,0}};
    FBuildEvidence E;
    E.HasAnchor=true; E.Part=Request.Part; E.Clearance=EClearance::Blocked;
    E.Ground.fill({true,-FoundationDepthCm});
    TestTrue(TEXT("blocked"),ERH2InventoryBridge::TryCommitLogicalBuild(Layout,Request,E,Inventory).Status==ETransactionStatus::Obstructed);
    TestEqual(TEXT("blocked retains both stacks"),Inventory->GetItemCount(Wood),8);
    E.Clearance=EClearance::Clear;
    TestTrue(TEXT("paid across two stacks"),ERH2InventoryBridge::TryCommitLogicalBuild(Layout,Request,E,Inventory).Status==ETransactionStatus::Success);
    TestEqual(TEXT("exact debit"),Inventory->GetItemCount(Wood),0);
    TestEqual(TEXT("one foundation"),static_cast<int32>(Layout.FoundationCount()),1);
    TestTrue(TEXT("duplicate rejected"),ERH2InventoryBridge::TryCommitLogicalBuild(Layout,Request,E,Inventory).Status==ETransactionStatus::PlacementRejected);
    Request.Action=EBuildAction::Remove;
    TestTrue(TEXT("remove no refund"),ERH2InventoryBridge::TryCommitLogicalBuild(Layout,Request,{},Inventory).Status==ETransactionStatus::Success);
    TestEqual(TEXT("no duplicate credit"),Inventory->GetItemCount(Wood),0);
    const FName Stone(TEXT("Stone")),Metal(TEXT("Metal"));
    Inventory->InventorySlots.SetNum(3);
    Inventory->InventorySlots[0].ItemID=Stone;
    Inventory->InventorySlots[0].Quantity=7;
    Inventory->InventorySlots[1].ItemID=Stone;
    Inventory->InventorySlots[1].Quantity=9;
    Inventory->InventorySlots[2].ItemID=Metal;
    Inventory->InventorySlots[2].Quantity=24;
    TestFalse(TEXT("insufficient stone rejected"),ERH2InventoryBridge::TryDebitUpgrade(Inventory,EBuildTier::Stone,17));
    TestEqual(TEXT("stone unchanged"),Inventory->GetItemCount(Stone),16);
    TestTrue(TEXT("stone debited across stacks"),ERH2InventoryBridge::TryDebitUpgrade(Inventory,EBuildTier::Stone,16));
    TestEqual(TEXT("zero stone"),Inventory->GetItemCount(Stone),0);
    TestEqual(TEXT("metal untouched"),Inventory->GetItemCount(Metal),24);
    TestTrue(TEXT("metal debit"),ERH2InventoryBridge::TryDebitUpgrade(Inventory,EBuildTier::Metal,24));
    TestEqual(TEXT("zero metal"),Inventory->GetItemCount(Metal),0);
    Inventory->InventorySlots.SetNum(1);
    Inventory->InventorySlots[0]=FERInventoryItem();
    TestTrue(TEXT("withdraw into empty inventory"),ERH2InventoryBridge::TryTransferStorage(Inventory,EStoredResource::Wood,5,false));
    TestEqual(TEXT("five wood withdrawn"),Inventory->GetItemCount(Wood),5);
    TestTrue(TEXT("deposit two"),ERH2InventoryBridge::TryTransferStorage(Inventory,EStoredResource::Wood,2,true));
    TestEqual(TEXT("three wood remaining"),Inventory->GetItemCount(Wood),3);
    Inventory->InventorySlots[0].MaxStack=4;
    TestFalse(TEXT("partial withdrawal rolled back"),ERH2InventoryBridge::TryTransferStorage(Inventory,EStoredResource::Wood,2,false));
    TestEqual(TEXT("partial add did not change stack"),Inventory->GetItemCount(Wood),3);
    return true;
}
#endif
