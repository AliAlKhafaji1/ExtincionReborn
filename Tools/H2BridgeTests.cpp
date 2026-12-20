#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUtilities.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingSettlement.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    for(auto Kind:{EFurniture::BridgeNorthSouth,EFurniture::BridgeEastWest})
    {
        const auto Side=Kind==EFurniture::BridgeNorthSouth?ESide::North:ESide::East;
        FCell A,B;
        assert(TryAdjacent({0,0},Side,A) && TryAdjacent({0,0},OppositeSide(Side),B));
        FOccupancy L;
        assert(L.AddFoundation(A)==EPlacementResult::Success);
        const FFurnishRequest R{Kind,EBuildAction::Place,{0,0,45},{0,0,45}};
        FFurnishings F,Out;
        auto Clear=[](FBox){return true;};
        assert(PrepareFurnish(L.Capture(),F,R,20,Clear,Out).Status==EFurnishStatus::Unsupported);
        assert(L.AddFoundation(B)==EPlacementResult::Success);
        assert(PrepareFurnish(L.Capture(),F,R,19,Clear,Out).Status==EFurnishStatus::InsufficientWood);
        assert(PrepareFurnish(L.Capture(),F,R,20,[](FBox){return false;},Out).Status==EFurnishStatus::Blocked);
        assert(PrepareFurnish(L.Capture(),F,R,20,Clear,Out).Status==EFurnishStatus::Success);
        F=Out;
        std::vector<FBox> Boxes;
        assert(TryFurnitureGeometry({0,0},Kind,Boxes) && Boxes.size()==3);
        assert(Boxes[0].Z+Boxes[0].SizeZ/2==0);
        std::vector<FSettlementGroup> Groups;
        assert(TryAnalyzeSettlement(L.Capture(),Groups,F) && Groups.size()==1 && Groups[0].FoundationTiles==2);
        F.emplace(A,FFurnitureRecord{EFurniture::SolarPanel,{}});
        F.emplace(B,FFurnitureRecord{EFurniture::Lamp,{}});
        std::vector<FUtilityGroup> Utilities;
        assert(TryAnalyzeUtilities(L.Capture(),F,true,Utilities) && Utilities.size()==1 && Utilities[0].PoweredLamps.count(B)==1);
        assert(L.AddFoundation({0,0})==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
        assert(L.RemoveFoundation({0,0})==EPlacementResult::Success);
        assert(L.AddEdge(A,OppositeSide(Side),EEdgePart::Wall)==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
        assert(L.RemoveEdge(A,OppositeSide(Side))==EPlacementResult::Success);
        assert(L.RemoveFoundation(B)==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
    }
    std::cout<<"PASS: one-gap bridges, two banks, costs, clearance, bounded geometry, support and utility connectivity\n";
}
