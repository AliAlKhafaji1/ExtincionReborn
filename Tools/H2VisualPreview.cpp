#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingVisualDetails.h"
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy L;
    if(L.AddFoundation({0,0})!=EPlacementResult::Success ||
        L.AddEdge({0,0},ESide::South,EEdgePart::DoorFrame)!=EPlacementResult::Success ||
        L.AddEdge({0,0},ESide::East,EEdgePart::WindowFrame)!=EPlacementResult::Success ||
        L.AddEdge({0,0},ESide::North,EEdgePart::Wall)!=EPlacementResult::Success ||
        L.AddEdge({0,0},ESide::West,EEdgePart::Wall)!=EPlacementResult::Success ||
        L.AddRoof({0,0})!=EPlacementResult::Success) return 1;
    auto S=L.Capture();
    for(auto Tier:{EBuildTier::Wood,EBuildTier::Stone,EBuildTier::Metal})
    {
        std::vector<FTierBox> Cores,Details;
        if(!TryBuildTierGeometry(S,{}, {},Cores)) return 2;
        for(auto& E:Cores) E.Tier=Tier;
        if(!TryMakeStructuralDetails(Cores,Details)) return 3;
        const auto Write=[&](const std::vector<FTierBox>& Boxes,bool Detail)
        {
            for(const auto& E:Boxes)
            {
                const auto& B=E.Box;
                std::cout<<static_cast<int>(Tier)<<','<<Detail<<','<<B.X+450*static_cast<int>(Tier)<<','<<B.Y<<','<<B.Z<<','<<B.SizeX<<','<<B.SizeY<<','<<B.SizeZ<<'\n';
            }
        };
        Write(Cores,false);Write(Details,true);
    }
}
