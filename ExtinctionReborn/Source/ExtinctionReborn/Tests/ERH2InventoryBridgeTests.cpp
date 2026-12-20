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
    return true;
}
#endif
