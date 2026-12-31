#include "../ERBuildingPlacement.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingPlacementRules, "ExtinctionReborn.H2.BuildingPlacement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingPlacementRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    FOccupancy Layout;
    FOccupancySnapshot Preview;
    const FBuildRequest Request{EBuildPart::Foundation,EBuildAction::Place,{0,0,160},{0,0,0}};
    TestTrue(TEXT("preview succeeds"),PreviewPlacement(Layout,Request,Preview)==EBuildStatus::Success);
    TestEqual(TEXT("live unchanged"),static_cast<int32>(Layout.FoundationCount()),0);
    TestTrue(TEXT("confirm succeeds"),ApplyPlacement(Layout,Request)==EBuildStatus::Success);
    TestTrue(TEXT("revalidation rejects duplicate"),ApplyPlacement(Layout,Request)==EBuildStatus::Occupied);
    return true;
}
#endif
