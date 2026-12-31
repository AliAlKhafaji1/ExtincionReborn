#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingVisualDetails.h"
#include <array>
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
bool IsOnSurface(const FBox& C,const FBox& B)
{
    auto Within=[](double A,double Size,double Origin,double Extent)
    {return std::abs(A-Origin)+Size/2<=Extent/2+1e-8;};
    const bool XY=Within(B.X,B.SizeX,C.X,C.SizeX) && Within(B.Y,B.SizeY,C.Y,C.SizeY);
    const bool XZ=Within(B.X,B.SizeX,C.X,C.SizeX) && Within(B.Z,B.SizeZ,C.Z,C.SizeZ);
    const bool YZ=Within(B.Y,B.SizeY,C.Y,C.SizeY) && Within(B.Z,B.SizeZ,C.Z,C.SizeZ);
    const double Relief=DetailReliefCm/4;
    return (XY && std::abs(B.Z-(C.Z+C.SizeZ/2+Relief))<1e-8) ||
        (XZ && std::abs(std::abs(B.Y-C.Y)-(C.SizeY/2+Relief))<1e-8) ||
        (YZ && std::abs(std::abs(B.X-C.X)-(C.SizeX/2+Relief))<1e-8);
}
int main()
{
    auto House=MakeDemoHouse(true);
    FClosedDoors Closed;
    FWallKey Door;
    assert(TryWallKey({0,0},ESide::South,Door));
    Closed.insert(Door);
    std::vector<FTierBox> Cores,Details,Again;
    assert(TryBuildTierGeometry(House,Closed,{},Cores));
    auto Original=Cores;
    std::array<std::size_t,3> Counts{};
    for(auto Tier:{EBuildTier::Wood,EBuildTier::Stone,EBuildTier::Metal})
    {
        for(auto& E:Cores) E.Tier=Tier;
        assert(TryMakeStructuralDetails(Cores,Details) && !Details.empty());
        Counts[static_cast<std::size_t>(Tier)]=Details.size();
        for(const auto& Detail:Details)
        {
            assert(Detail.Tier==Tier && ValidVisualBox(Detail.Box));
            bool Matches=false;
            for(const auto& Core:Cores) if(IsOnSurface(Core.Box,Detail.Box)) Matches=true;
            assert(Matches);
        }
        assert(TryMakeStructuralDetails(Cores,Again) && Again.size()==Details.size());
        for(std::size_t I=0;I<Details.size();++I)
            assert(Details[I].Box.X==Again[I].Box.X && Details[I].Box.Y==Again[I].Box.Y &&
                Details[I].Box.Z==Again[I].Box.Z);
    }
    assert(Counts[0]!=Counts[1] && Counts[1]!=Counts[2] && Counts[0]!=Counts[2]);
    assert(Cores.size()==Original.size());
    auto Invalid=Cores;Invalid[0].Box.SizeX=-1;
    assert(!TryMakeStructuralDetails(Invalid,Details) && Details.size()==Again.size());
    std::vector<FTierBox> Large(MaxVisualDetailBoxes,{{0,0,125,300,15,250},EBuildTier::Stone});
    assert(!TryMakeStructuralDetails(Large,Details) && Details.size()==Again.size());
    std::cout<<"PASS: deterministic tier surface relief, door/window bounds, unchanged core geometry and detail budget\n";
}
