#include "../ERBuildingOccupancy.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingSnapshotRules, "ExtinctionReborn.H2.BuildingSnapshot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingSnapshotRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    using R = EPlacementResult;
    using S = ERestoreResult;
    FOccupancy Original;
    const FCell Corner{-MaxCell, -MaxCell};
    TestTrue(TEXT("foundation"), Original.AddFoundation(Corner) == R::Success);
    TestTrue(TEXT("minimum boundary edge"), Original.AddEdge(Corner, ESide::West, EEdgePart::DoorFrame) == R::Success);
    const auto Snapshot = Original.Capture();
    FOccupancy Restored;
    TestTrue(TEXT("restore"), Restored.Restore(Snapshot) == S::Success);
    EEdgePart Part = EEdgePart::Wall;
    TestTrue(TEXT("foundation and edge restored"), Restored.HasFoundation(Corner) &&
        Restored.TryGetEdge(Corner, ESide::West, Part) && Part == EEdgePart::DoorFrame);
    auto Invalid = Snapshot;
    Invalid.Foundations.clear();
    TestTrue(TEXT("unsupported edge rejected"), Restored.Restore(Invalid) == S::InvalidEdge);
    TestTrue(TEXT("previous layout retained"), Restored.FoundationCount() == 1 && Restored.EdgeCount() == 1);
    TestTrue(TEXT("restored support protected"), Restored.RemoveFoundation(Corner) == R::WouldRemoveSupport);
    TestTrue(TEXT("empty layout restores"), Restored.Restore(FOccupancySnapshot{}) == S::Success &&
        Restored.FoundationCount() == 0 && Restored.EdgeCount() == 0);
    return true;
}
#endif
