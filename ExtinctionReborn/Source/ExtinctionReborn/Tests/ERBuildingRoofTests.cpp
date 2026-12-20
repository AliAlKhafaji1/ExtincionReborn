#include "../ERBuildingGeometry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingRoofRules, "ExtinctionReborn.H2.BuildingRoof",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingRoofRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    using R = EPlacementResult;
    FOccupancy House;
    TestTrue(TEXT("roof missing support rejected"), House.AddRoof({0,0}) == R::Unsupported);
    TestTrue(TEXT("house restored"), House.Restore(MakeDemoHouse(true)) == ERestoreResult::Success);
    TestEqual(TEXT("four roof tiles"), static_cast<int32>(House.RoofCount()), 4);
    TestTrue(TEXT("wall removal guarded"), House.RemoveEdge({0,0}, ESide::South) == R::WouldRemoveSupport);
    TestTrue(TEXT("roof removable"), House.RemoveRoof({0,0}) == R::Success);
    TestTrue(TEXT("wall now removable"), House.RemoveEdge({0,0}, ESide::South) == R::Success);
    std::vector<ERBuildingLayout::FBox> Boxes;
    TestTrue(TEXT("roofed geometry"), TryBuildGeometry(MakeDemoHouse(true), Boxes));
    TestEqual(TEXT("21 boxes"), static_cast<int32>(Boxes.size()), 21);
    return true;
}
#endif
