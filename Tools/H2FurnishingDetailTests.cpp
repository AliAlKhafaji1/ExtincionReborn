#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingFurnishingDetails.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
static bool Same(const FTierBox& A,const FTierBox& B)
{
    const auto& X=A.Box;const auto& Y=B.Box;
    return A.Tier==B.Tier && X.X==Y.X && X.Y==Y.Y && X.Z==Y.Z &&
        X.SizeX==Y.SizeX && X.SizeY==Y.SizeY && X.SizeZ==Y.SizeZ;
}
int main()
{
    auto House=MakeDemoHouse(true);
    FOccupancy L;
    assert(L.Restore(House)==ERestoreResult::Success);
    const FCell C=House.Foundations.front();
    for(auto Type:{EFurniture::Chest,EFurniture::Table,EFurniture::Bed,EFurniture::SolarPanel,
        EFurniture::Lamp,EFurniture::WaterTank,EFurniture::Planter,EFurniture::Generator})
    {
        FFurnishings F{{C,{Type,{}}}};
        std::vector<FTierBox> D,A;
        assert(TryAppendFurnishingDetails(House,F,{},{},D) && !D.empty());
        assert(TryAppendFurnishingDetails(House,F,{},{},A) && A.size()==D.size());
        for(std::size_t I=0;I<D.size();++I)
        {
            assert(Same(D[I],A[I]) && ValidVisualBox(D[I].Box));
            const FBox& B=D[I].Box;
            assert(std::abs(B.X-C.X*CellSizeCm)+B.SizeX/2<150);
            assert(std::abs(B.Y-C.Y*CellSizeCm)+B.SizeY/2<150);
        }
        if(IsUpperFurniture(Type))
        {
            FUpperStorey U;U.Furniture=F;
            A.clear();assert(TryAppendFurnishingDetails(House,{},U,{},A) && A.size()==D.size());
            for(std::size_t I=0;I<A.size();++I)
            {A[I].Box.Z-=UpperStoreyZ;assert(std::abs(A[I].Box.Z-D[I].Box.Z)<1e-8);}
        }
    }
    for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
    {
        FOccupancy StairLayout;
        assert(StairLayout.Restore(House)==ERestoreResult::Success);
        const FCell Landing=Side==ESide::North?FCell{0,0}:Side==ESide::East?FCell{0,0}:FCell{1,1};
        FCell Start;assert(TryAdjacent(Landing,OppositeSide(Side),Start));
        assert(StairLayout.AddFoundation(Start)==EPlacementResult::Success);
        FFurnishings F{{Start,{static_cast<EFurniture>(static_cast<int>(EFurniture::StairNorth)+static_cast<int>(Side)),{}}}};
        std::vector<FTierBox> D;
        assert(TryAppendFurnishingDetails(StairLayout.Capture(),F,{},{},D) && D.size()==15);
        assert(D.front().Box.Z<D.back().Box.Z && D.back().Box.Z>UpperStoreyZ);
    }
    for(auto Type:{EFurniture::BridgeNorthSouth,EFurniture::BridgeEastWest})
    {
        FOccupancy Bridge;
        const bool X=Type==EFurniture::BridgeEastWest;
        assert(Bridge.AddFoundation({X?-1:0,X?0:-1})==EPlacementResult::Success);
        assert(Bridge.AddFoundation({X?1:0,X?0:1})==EPlacementResult::Success);
        FFurnishings F{{{0,0},{Type,{}}}};
        std::vector<FTierBox> D;
        assert(TryAppendFurnishingDetails(Bridge.Capture(),F,{},{},D) && D.size()==14);
    }
    FUtilityNetwork N;N.Explicit=true;
    FWallKey East,North;
    assert(TryWallKey({0,0},ESide::East,East) && TryWallKey({0,0},ESide::North,North));
    N.Links={East,North};
    std::vector<FTierBox> D;
    assert(TryAppendFurnishingDetails(House,{},{},N,D) && D.size()==4);
    int AlongX=0,AlongY=0;
    for(const auto& E:D)
    {
        assert(ValidVisualBox(E.Box) && E.Box.Z>0);
        if(E.Box.SizeX==300) ++AlongX;
        if(E.Box.SizeY==300) ++AlongY;
    }
    assert(AlongX==2 && AlongY==2);
    auto Bad=N;Bad.Explicit=false;
    assert(!TryAppendFurnishingDetails(House,{},{},Bad,D) && D.size()==4);
    FFurnishings Invalid{{{99,99},{EFurniture::Bed,{}}}};
    assert(!TryAppendFurnishingDetails(House,Invalid,{},{},D) && D.size()==4);
    std::vector<FTierBox> Full(MaxVisualDetailBoxes,D.front());
    assert(!TryAppendFurnishingDetails(House,{},{},N,Full) && Full.size()==MaxVisualDetailBoxes);
    assert(Same(Full.back(),D.front()));
    std::cout<<"PASS: deterministic furnishing accents on both floors, stair/bridge details, explicit connection markers and atomic budget fallback\n";
}
