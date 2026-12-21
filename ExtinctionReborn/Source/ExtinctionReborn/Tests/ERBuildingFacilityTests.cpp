#include "../ERBuildingPens.h"
#include "../ERBuildingUtilities.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERH2FacilityRules,"ExtinctionReborn.H2.Facilities",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERH2FacilityRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    FOccupancy L;
    if(L.AddFoundation({0,0})!=EPlacementResult::Success ||
        L.AddFoundation({1,0})!=EPlacementResult::Success) return false;
    FFurnishings F{{{0,0},{EFurniture::WaterTank,{},18,0}},{{1,0},{EFurniture::Greenhouse,{}}}};
    FUtilityNetwork N;N.Explicit=true;N.Separate=true;
    FWallKey Link;
    if(!TryWallKey({0,0},ESide::East,Link)) return false;
    N.WaterLinks.insert(Link);
    FWaterStep Step;
    TestTrue(TEXT("dark pulse"),TryAdvanceWater(L.Capture(),F,false,Step,N,false));
    TestEqual(TEXT("dark greenhouse does not grow"),F.at({1,0}).Growth,0);
    TestTrue(TEXT("daylight pulse"),TryAdvanceWater(L.Capture(),F,false,Step,N,true));
    TestEqual(TEXT("greenhouse water demand"),Step.Consumed,TestGreenhouseDemand);
    TestEqual(TEXT("greenhouse growth"),F.at({1,0}).Growth,1);
    FOccupancy Pen;
    if(Pen.AddFoundation({0,0})!=EPlacementResult::Success) return false;
    for(auto Side:{ESide::North,ESide::East,ESide::West})
        if(Pen.AddEdge({0,0},Side,EEdgePart::Fence)!=EPlacementResult::Success) return false;
    if(Pen.AddEdge({0,0},ESide::South,EEdgePart::GateFrame)!=EPlacementResult::Success) return false;
    FWallKey Gate;
    if(!TryWallKey({0,0},ESide::South,Gate)) return false;
    FClosedDoors Closed;
    std::vector<FAnimalPen> Pens;
    if(!TestTrue(TEXT("open pen analysis"),TryAnalyzeAnimalPens(Pen.Capture(),Closed,{},Pens)) ||
        !TestEqual(TEXT("one pen candidate"),static_cast<int32>(Pens.size()),1)) return false;
    TestFalse(TEXT("open gate not ready"),Pens[0].IsReady());
    Closed.insert(Gate);
    if(!TestTrue(TEXT("closed pen analysis"),TryAnalyzeAnimalPens(Pen.Capture(),Closed,{},Pens)) ||
        Pens.size()!=1) return false;
    TestTrue(TEXT("closed pen ready"),Pens[0].IsReady());
    return true;
}
#endif
