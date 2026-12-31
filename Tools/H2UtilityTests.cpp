#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUtilities.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy Layout;
    for(int X=0;X<6;++X) assert(Layout.AddFoundation({X,0})==EPlacementResult::Success);
    assert(Layout.AddFoundation({10,0})==EPlacementResult::Success);
    FFurnishings Furniture;
    Furniture.emplace(FCell{0,0},FFurnitureRecord{EFurniture::SolarPanel,{}});
    for(int X=1;X<=3;++X) Furniture.emplace(FCell{X,0},FFurnitureRecord{EFurniture::Lamp,{}});
    Furniture.emplace(FCell{4,0},FFurnitureRecord{EFurniture::WaterTank,{}});
    Furniture.emplace(FCell{5,0},FFurnitureRecord{EFurniture::Planter,{}});
    Furniture.emplace(FCell{10,0},FFurnitureRecord{EFurniture::Lamp,{}});
    std::vector<FUtilityGroup> Groups;
    auto S=Layout.Capture();
    assert(TryAnalyzeUtilities(S,Furniture,true,Groups) && Groups.size()==2);
    assert(Groups[0].PowerAvailable==2 && Groups[0].PowerDemand==3 && Groups[0].PoweredLamps.size()==2);
    assert(Groups[0].PoweredLamps.count({1,0})==1 && Groups[0].PoweredLamps.count({2,0})==1);
    assert(Groups[0].WaterCapacity==100 && Groups[0].Planters==1);
    assert(Groups[1].PoweredLamps.empty() && Groups[1].PowerDemand==1);
    assert(TryAnalyzeUtilities(S,Furniture,false,Groups) && Groups[0].PoweredLamps.empty());
    assert(Layout.AddEdge({0,0},ESide::North,EEdgePart::Wall)==EPlacementResult::Success);
    assert(Layout.AddEdge({0,0},ESide::South,EEdgePart::Wall)==EPlacementResult::Success);
    assert(Layout.AddRoof({0,0})==EPlacementResult::Success);
    assert(TryAnalyzeUtilities(Layout.Capture(),Furniture,true,Groups) && Groups[0].PowerAvailable==0);
    Furniture.emplace(FCell{99,99},FFurnitureRecord{EFurniture::Lamp,{}});
    assert(!TryAnalyzeUtilities(S,Furniture,true,Groups) && Groups.size()==2);
    std::cout<<"PASS: isolated foundation networks, deterministic limited power, roof shading, sunlight toggle and utility capacities\n";
}
