#pragma once
#include "ERBuildingUpperStorey.h"
#include <algorithm>

namespace ERBuildingLayout
{
    // Roofed zones linked by horizontal openings; not actual weather,
    // ventilation, navigation, thermal or multiplayer ownership simulation.
    struct FShelterZone
    {
        FCell Id;
        int Level=0;
        std::vector<FCell> Tiles;
        std::size_t ExposedEdges=0, Beds=0, Chests=0, Tables=0;
        double AreaSquareMeters() const { return Tiles.size()*9.0; }
        bool IsEnclosed() const { return !Tiles.empty() && ExposedEdges==0; }
    };
    inline bool BlocksShelterOpening(const FOccupancy& Layout,const FClosedDoors& Closed,FCell Tile,ESide Side)
    {
        EEdgePart Part;
        if(!Layout.TryGetEdge(Tile,Side,Part)) return false;
        if(Part==EEdgePart::Wall) return true;
        FWallKey Key;
        return Part==EEdgePart::DoorFrame && TryWallKey(Tile,Side,Key) && Closed.count(Key)!=0;
    }
    inline bool TryAnalyzeShelterLevel(const FOccupancySnapshot& S,const FClosedDoors& Closed,
        const FFurnishings& Furniture,int Level,std::vector<FShelterZone>& Out)
    {
        if(Level<0 || Level>1 || !ValidateFurnishings(S,Furniture)) return false;
        FOccupancy Layout;
        std::vector<FBox> Panels;
        if(Layout.Restore(S)!=ERestoreResult::Success || !TryDoorGeometry(S,Closed,Panels)) return false;
        std::set<FCell,FCellLess> Unvisited(S.Roofs.begin(),S.Roofs.end());
        std::vector<FShelterZone> Zones;
        while(!Unvisited.empty())
        {
            FShelterZone Zone;
            Zone.Id=*Unvisited.begin();Zone.Level=Level;
            Zone.Tiles.push_back(Zone.Id);Unvisited.erase(Zone.Id);
            for(std::size_t I=0;I<Zone.Tiles.size();++I)
            {
                const FCell Tile=Zone.Tiles[I];
                const auto F=Furniture.find(Tile);
                if(F!=Furniture.end())
                {
                    if(F->second.Kind==EFurniture::Chest) ++Zone.Chests;
                    if(F->second.Kind==EFurniture::Bed) ++Zone.Beds;
                    if(F->second.Kind==EFurniture::Table) ++Zone.Tables;
                }
                for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
                {
                    if(BlocksShelterOpening(Layout,Closed,Tile,Side)) continue;
                    FCell Neighbor;
                    if(!TryAdjacent(Tile,Side,Neighbor) || !Layout.HasRoof(Neighbor))
                    {++Zone.ExposedEdges;continue;}
                    if(Unvisited.erase(Neighbor)) Zone.Tiles.push_back(Neighbor);
                }
            }
            // Stable presentation regardless of traversal/order of saved records.
            std::sort(Zone.Tiles.begin(),Zone.Tiles.end(),FCellLess{});
            Zones.push_back(std::move(Zone));
        }
        Out.swap(Zones);return true;
    }
    inline bool TryAnalyzeShelter(const FOccupancySnapshot& Base,const FClosedDoors& Doors,
        const FFurnishings& Ground,const FUpperStorey& Upper,std::vector<FShelterZone>& Out)
    {
        FOccupancy Virtual;
        if(!TryMakeUpperLayout(Base,Ground,Upper,Virtual)) return false;
        std::vector<FShelterZone> GroundZones,UpperZones;
        if(!TryAnalyzeShelterLevel(Base,Doors,Ground,0,GroundZones) ||
            !TryAnalyzeShelterLevel(Virtual.Capture(),Upper.ClosedDoors,Upper.Furniture,1,UpperZones)) return false;
        GroundZones.insert(GroundZones.end(),UpperZones.begin(),UpperZones.end());
        Out.swap(GroundZones);return true;
    }
}
