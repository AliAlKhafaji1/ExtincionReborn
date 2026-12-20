#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingTierGeometry.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingRestore.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingSettlement.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy Layout;
    assert(Layout.AddFoundation({0,0})==EPlacementResult::Success);
    assert(Layout.AddEdge({0,0},ESide::North,EEdgePart::Fence)==EPlacementResult::Success);
    assert(Layout.AddEdge({0,0},ESide::South,EEdgePart::GateFrame)==EPlacementResult::Success);
    assert(Layout.RoofSupportCount({0,0})==0);
    assert(Layout.AddRoof({0,0})==EPlacementResult::Unsupported);
    assert(Layout.AddEdge({0,0},ESide::East,EEdgePart::Wall)==EPlacementResult::Success);
    assert(Layout.AddEdge({0,0},ESide::West,EEdgePart::Wall)==EPlacementResult::Success);
    assert(Layout.AddRoof({0,0})==EPlacementResult::Success);
    assert(Layout.RemoveEdge({0,0},ESide::North)==EPlacementResult::Success);
    assert(Layout.RemoveEdge({0,0},ESide::East)==EPlacementResult::WouldRemoveSupport);
    assert(Layout.AddEdge({0,0},ESide::North,EEdgePart::Fence)==EPlacementResult::Success);
    auto S=Layout.Capture();
    assert(S.Version==3);
    FOccupancy Loaded;
    assert(Loaded.Restore(S)==ERestoreResult::Success);
    auto Old=MakeDemoHouse(true);Old.Version=2;
    assert(Loaded.Restore(Old)==ERestoreResult::Success && Loaded.Capture().Version==3);
    auto Bad=S;Bad.Version=2;
    assert(Loaded.Restore(Bad)==ERestoreResult::InvalidEdge && Loaded.FoundationCount()==4);
    std::vector<FBuildRequest> Requests;
    assert(TryMakeRestoreRequests(S,Requests) && Requests.size()==6);
    int Perimeter=0;
    for(const auto& Req:Requests) if(Req.Part==EBuildPart::Fence || Req.Part==EBuildPart::GateFrame) ++Perimeter;
    assert(Perimeter==2 && WoodCost(EBuildPart::Fence)==4 && WoodCost(EBuildPart::GateFrame)==6);
    FClosedDoors Closed;
    const FBuildRequest Gate{EBuildPart::GateFrame,EBuildAction::Place,{0,-150,125},{0,-150,125}};
    auto Door=Gate;Door.Part=EBuildPart::DoorFrame;
    assert(!PrepareDoorToggle(S,Closed,Door,[](FBox){return true;},Closed));
    assert(!PrepareDoorToggle(S,Closed,Gate,[](FBox){return false;},Closed));
    assert(PrepareDoorToggle(S,Closed,Gate,[](FBox B){return B.SizeX==148 && B.SizeZ==148;},Closed));
    FUpgradeState Tier;
    Tier.emplace(FPieceKey{EBuildPart::GateFrame,{0,-1}},EBuildTier::Metal);
    std::vector<FTierBox> Boxes;
    assert(TryBuildTierGeometry(S,Closed,Tier,Boxes) && Boxes.size()==8);
    int Metal=0;
    for(const auto& B:Boxes) if(B.Tier==EBuildTier::Metal) ++Metal;
    assert(Metal==3);
    std::vector<FSettlementGroup> Groups;
    assert(TryAnalyzeSettlement(S,Groups) && Groups[0].ExteriorOpenEdges==2 && Groups[0].ExteriorEntrances==1);
    assert(!Groups[0].HasCompleteExteriorFrames());
    std::cout<<"PASS: fence/gate geometry, shared occupancy, roof safety, gate open/blocked/closed, tiers, v2 migration and settlement\n";
}
