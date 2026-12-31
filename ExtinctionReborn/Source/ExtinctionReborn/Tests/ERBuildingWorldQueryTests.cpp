#include "../ERBuildingWorldQueries.h"
#include "../ERH2WorldQueryBridge.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingWorldQueryRules,"ExtinctionReborn.H2.WorldQueryPlan",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingWorldQueryRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    FBuildRequest Request{EBuildPart::Foundation,EBuildAction::Place,{0,0,160},{0,0,0}};
    FBuildQueryPlan Plan;
    TestTrue(TEXT("foundation plan"),TryMakeWorldQueryPlan(Request,Plan));
    TestEqual(TEXT("nine traces"),static_cast<int32>(Plan.GroundTraces.size()),9);
    TestEqual(TEXT("one clearance shape"),static_cast<int32>(Plan.ClearanceBoxes.size()),1);
    const auto Evidence=ERH2WorldQueryBridge::GatherPlacementEvidence(nullptr,FTransform::Identity,Request,nullptr);
    TestFalse(TEXT("missing world rejected"),Evidence.HasAnchor);
    TestTrue(TEXT("unknown clearance"),Evidence.Clearance==EClearance::Unknown);
    return true;
}
#endif
