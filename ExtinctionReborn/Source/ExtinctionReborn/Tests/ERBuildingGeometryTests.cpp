#include "../ERBuildingGeometry.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingGeometryRules, "ExtinctionReborn.H2.BuildingGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingGeometryRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    std::vector<ERBuildingLayout::FBox> Boxes;
    const auto House = MakeDemoHouse();
    TestTrue(TEXT("geometry built"), TryBuildGeometry(House, Boxes));
    TestEqual(TEXT("seventeen geometry boxes"), static_cast<int32>(Boxes.size()), 17);
    for (const auto& Box : Boxes)
        TestTrue(TEXT("positive dimensions"), Box.SizeX > 0 && Box.SizeY > 0 && Box.SizeZ > 0);
    auto Invalid = House;
    Invalid.Foundations.clear();
    TestFalse(TEXT("invalid geometry rejected"), TryBuildGeometry(Invalid, Boxes));
    TestEqual(TEXT("previous geometry retained"), static_cast<int32>(Boxes.size()), 17);
    return true;
}
#endif
