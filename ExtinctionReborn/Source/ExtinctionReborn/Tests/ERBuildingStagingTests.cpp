#include "../ERBuildingStaging.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingStagingRules,"ExtinctionReborn.H2.BuildingStaging",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingStagingRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    FOccupancy Layout;
    FBuildRequest Request{EBuildPart::Foundation,EBuildAction::Place,{0,0,160},{0,0,0}};
    FBuildEvidence E;
    E.HasAnchor=true; E.Clearance=EClearance::Clear;
    E.Ground.fill({true,-FoundationDepthCm});
    bool bDiscarded=false,bPublished=false;
    int Wood=8;
    const auto Fail=CommitStagedBuild(Layout,Request,Wood,E,
        [](const FOccupancySnapshot&){return false;},[&](){bDiscarded=true;},
        [&](int Amount){Wood-=Amount;return true;},[&](){bPublished=true;});
    TestTrue(TEXT("stage failure"),Fail.Status==ETransactionStatus::WorldStageRejected);
    TestTrue(TEXT("discarded not published"),bDiscarded && !bPublished);
    TestEqual(TEXT("wood untouched"),Wood,8);
    TestEqual(TEXT("layout untouched"),static_cast<int32>(Layout.FoundationCount()),0);
    return true;
}
#endif
