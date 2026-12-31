#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingRestore.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingAim.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace ERBuildingLayout;
using P=EBuildPart;
int main()
{
    FPoint3 Out{99,99,99};
    assert(TryAimAtBuildPlane(P::Foundation,{0,0,160},{1,0,-1},Out));
    assert(std::abs(Out.X-160)<1e-9 && Out.Z==0);
    assert(TryAimAtBuildPlane(P::Roof,{0,0,160},{0,1,1},Out) && std::abs(Out.Y-90)<1e-9);
    assert(!TryAimAtBuildPlane(P::Roof,{0,0,160},{1,0,-1},Out) && Out.Z==250);
    assert(!TryAimAtBuildPlane(P::Wall,{0,0,160},{1,0,0},Out));
    assert(!TryAimAtBuildPlane(P::Wall,{0,0,160},{0,0,0},Out));
    assert(!TryAimAtBuildPlane(P::Wall,{0,0,160},{0,0,std::numeric_limits<double>::quiet_NaN()},Out));

    const auto House=MakeDemoHouse(true);
    std::vector<FBuildRequest> Commands;
    assert(TryMakeRestoreRequests(House,Commands) && Commands.size()==16);
    FOccupancy Live;
    assert(Live.AddFoundation({10,10})==EPlacementResult::Success);
    int Checks=0; bool Block=false;
    auto Evidence=[&](const FBuildRequest& R)
    {
        ++Checks;
        FBuildEvidence E;
        FResolvedPlacement Resolved;
        assert(ResolvePlacement(R,Resolved)==EBuildStatus::Success);
        E.HasAnchor=true;E.Part=R.Part;E.Anchor=Resolved.Anchor;
        E.Clearance=Block && Checks==8?EClearance::Blocked:EClearance::Clear;
        E.Ground.fill({true,-FoundationDepthCm});
        return E;
    };
    Block=true;
    assert(!PrepareIsolatedRestore(House,Evidence,Live));
    assert(Checks==8 && Live.FoundationCount()==1 && Live.HasFoundation({10,10}));
    Block=false;Checks=0;
    assert(PrepareIsolatedRestore(House,Evidence,Live) && Checks==16);
    assert(Live.FoundationCount()==4 && Live.EdgeCount()==8 && Live.RoofCount()==4);
    auto Bad=House;Bad.Roofs.push_back(Bad.Roofs.front());
    Checks=0;
    assert(!PrepareIsolatedRestore(Bad,Evidence,Live) && Checks==0 && Live.RoofCount()==4);
    Bad=House;Bad.Foundations.resize(MaxIsolatedSavePieces+1);
    assert(!TryMakeRestoreRequests(Bad,Commands) && Commands.size()==16);
    auto Legacy=MakeDemoHouse(false);Legacy.Version=1;
    assert(PrepareIsolatedRestore(Legacy,Evidence,Live) && Live.RoofCount()==0);
    assert(PrepareIsolatedRestore(FOccupancySnapshot{},Evidence,Live) && Live.FoundationCount()==0);
    std::cout << "PASS: aim projection, invalid rays, 16-piece restore, blocked restore rollback, corrupt/oversize rejection, v1 migration and empty restore\n";
}
