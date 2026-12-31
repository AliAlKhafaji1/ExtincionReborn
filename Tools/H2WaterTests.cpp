#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUtilities.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy L;
    for(int X=0;X<3;++X) assert(L.AddFoundation({X,0})==EPlacementResult::Success);
    assert(L.AddFoundation({10,0})==EPlacementResult::Success);
    FFurnishings F;
    F.emplace(FCell{0,0},FFurnitureRecord{EFurniture::WaterTank,{}});
    F.emplace(FCell{1,0},FFurnitureRecord{EFurniture::Planter,{}});
    F.emplace(FCell{2,0},FFurnitureRecord{EFurniture::Planter,{}});
    F.emplace(FCell{10,0},FFurnitureRecord{EFurniture::Planter,{}});
    const auto S=L.Capture();
    FWaterStep Step;
    assert(TryAdvanceWater(S,F,false,Step) && Step.Grown==0);
    for(int I=1;I<=MatureGrowth;++I)
    {
        assert(TryAdvanceWater(S,F,true,Step) && Step.Collected==20 && Step.Consumed==20 && Step.Grown==2);
        assert(F.at({1,0}).Growth==I && F.at({2,0}).Growth==I && F.at({10,0}).Growth==0);
    }
    assert(TryAdvanceWater(S,F,true,Step) && Step.Consumed==0 && F.at({0,0}).Water==20);
    assert(!TryHarvestPlanter(F,{1,0},[](int){return false;}) && F.at({1,0}).Growth==MatureGrowth);
    int Credited=0;
    assert(TryHarvestPlanter(F,{1,0},[&](int N){Credited+=N;return true;}) && Credited==3 && F.at({1,0}).Growth==0);
    assert(!TryHarvestPlanter(F,{1,0},[&](int N){Credited+=N;return true;}) && Credited==3);
    assert(TryAdvanceWater(S,F,false,Step) && Step.Consumed==10 && Step.Grown==1 && F.at({0,0}).Water==10);
    F.at({0,0}).Water=99;
    assert(TryAdvanceWater(S,F,true,Step) && Step.Collected==1 && Step.Consumed==10);
    assert(L.AddEdge({0,0},ESide::North,EEdgePart::Wall)==EPlacementResult::Success);
    assert(L.AddEdge({0,0},ESide::South,EEdgePart::Wall)==EPlacementResult::Success);
    assert(L.AddRoof({0,0})==EPlacementResult::Success);
    assert(TryAdvanceWater(L.Capture(),F,true,Step) && Step.Collected==0);
    F.at({2,0}).Water=1;
    assert(!TryAdvanceWater(S,F,true,Step) && F.at({2,0}).Water==1);
    std::cout<<"PASS: tank capacity, rain/roof checks, independent networks, deterministic consumption, growth and harvest rollback\n";
}
