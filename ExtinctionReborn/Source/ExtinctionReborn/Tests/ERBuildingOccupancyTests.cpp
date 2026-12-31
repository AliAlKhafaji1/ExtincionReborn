#include "../ERBuildingOccupancy.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingOccupancyRules, "ExtinctionReborn.H2.BuildingOccupancy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingOccupancyRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    using R=EPlacementResult;
    using P=EEdgePart;
    FOccupancy O;
    TestTrue(TEXT("unsupported edge rejected"), O.AddEdge({0,0},ESide::North,P::Wall)==R::Unsupported);
    TestTrue(TEXT("foundation placed"), O.AddFoundation({0,0})==R::Success);
    TestTrue(TEXT("duplicate foundation rejected"), O.AddFoundation({0,0})==R::Occupied);
    TestTrue(TEXT("neighbor placed"), O.AddFoundation({1,0})==R::Success);
    TestTrue(TEXT("door frame placed"), O.AddEdge({0,0},ESide::East,P::DoorFrame)==R::Success);
    TestTrue(TEXT("opposite wall rejected"), O.AddEdge({1,0},ESide::West,P::Wall)==R::Occupied);
    TestTrue(TEXT("one of two supports removable"), O.RemoveFoundation({0,0})==R::Success);
    TestTrue(TEXT("last support protected"), O.RemoveFoundation({1,0})==R::WouldRemoveSupport);
    TestTrue(TEXT("edge removed via opposite side"), O.RemoveEdge({1,0},ESide::West)==R::Success);
    TestTrue(TEXT("foundation removable after edge"), O.RemoveFoundation({1,0})==R::Success);
    TestTrue(TEXT("empty occupancy"), O.FoundationCount()==0 && O.EdgeCount()==0);
    return true;
}
#endif
