#include "../ERBuildingTransaction.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingTransactionRules,"ExtinctionReborn.H2.BuildingTransaction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingTransactionRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    FOccupancy Layout;
    FBuildRequest Request{EBuildPart::Foundation,EBuildAction::Place,{0,0,160},{0,0,0}};
    FBuildEvidence E;
    E.HasAnchor=true; E.Part=EBuildPart::Foundation; E.Clearance=EClearance::Clear;
    E.Ground.fill({true,-FoundationDepthCm});
    int Wood=8;
    auto Debit=[&](int Amount){if(Wood<Amount)return false; Wood-=Amount;return true;};
    FOccupancySnapshot Preview;
    TestTrue(TEXT("preview success"),PreviewPaidBuild(Layout,Request,Wood,E,Preview).Status==ETransactionStatus::Success);
    TestEqual(TEXT("preview wood unchanged"),Wood,8);
    E.Clearance=EClearance::Blocked;
    TestTrue(TEXT("blocked rejected"),CommitPaidBuild(Layout,Request,Wood,E,Debit).Status==ETransactionStatus::Obstructed);
    TestEqual(TEXT("wood unchanged"),Wood,8);
    E.Clearance=EClearance::Clear;
    TestTrue(TEXT("paid placement"),CommitPaidBuild(Layout,Request,Wood,E,Debit).Status==ETransactionStatus::Success);
    TestEqual(TEXT("wood consumed once"),Wood,0);
    TestEqual(TEXT("one foundation"),static_cast<int32>(Layout.FoundationCount()),1);
    return true;
}
#endif
