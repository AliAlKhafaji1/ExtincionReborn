#pragma once
#include "ERBuildingDoors.h"
#include "ERBuildingFurnishings.h"

namespace ERBuildingLayout
{
    struct FSettlementGroup
    {
        FCell Id;
        std::size_t FoundationTiles=0,RoofTiles=0,ExteriorOpenEdges=0,ExteriorEntrances=0;
        double AreaSquareMeters() const { return FoundationTiles*9.0; }
        bool IsCovered() const { return FoundationTiles!=0 && RoofTiles==FoundationTiles; }
        bool HasCompleteExteriorFrames() const { return FoundationTiles!=0 && ExteriorOpenEdges==0; }
    };

    // Connected foundation islands, irrespective of internal walls. This is a
    // settlement overview, not weather sealing, ownership or pathfinding.
    inline bool TryAnalyzeSettlement(const FOccupancySnapshot& Snapshot,std::vector<FSettlementGroup>& Out,const FFurnishings& Furniture={})
    {
        FOccupancy Layout;
        if(Layout.Restore(Snapshot)!=ERestoreResult::Success || !ValidateFurnishings(Snapshot,Furniture)) return false;
        const auto Canonical=Layout.Capture();
        std::set<FCell,FCellLess> Unvisited(Canonical.Foundations.begin(),Canonical.Foundations.end());
        std::vector<FSettlementGroup> Groups;
        while(!Unvisited.empty())
        {
            FSettlementGroup Group;
            Group.Id=*Unvisited.begin();
            std::vector<FCell> Queue{Group.Id};
            Unvisited.erase(Group.Id);
            for(std::size_t I=0;I<Queue.size();++I)
            {
                const FCell Tile=Queue[I];
                ++Group.FoundationTiles;
                if(Layout.HasRoof(Tile)) ++Group.RoofTiles;
                for(const auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
                {
                    FCell Neighbor;
                    if(TryConnectedFoundation(Layout,Furniture,Tile,Side,Neighbor))
                    {
                        if(Unvisited.erase(Neighbor)) Queue.push_back(Neighbor);
                        if(std::abs(Neighbor.X-Tile.X)+std::abs(Neighbor.Y-Tile.Y)>1) ++Group.ExteriorOpenEdges;
                    }
                    else
                    {
                        EEdgePart Part;
                        if(!Layout.TryGetEdge(Tile,Side,Part)) ++Group.ExteriorOpenEdges;
                        else
                        {
                            if(!IsRoofSupport(Part)) ++Group.ExteriorOpenEdges;
                            if(Part==EEdgePart::DoorFrame || Part==EEdgePart::GateFrame) ++Group.ExteriorEntrances;
                        }
                    }
                }
            }
            Groups.push_back(Group);
        }
        Out.swap(Groups);
        return true;
    }
}
