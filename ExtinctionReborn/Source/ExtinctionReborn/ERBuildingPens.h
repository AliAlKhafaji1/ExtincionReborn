#pragma once
#include "ERBuildingFurnishings.h"
#include "ERBuildingDoors.h"
#include <algorithm>

namespace ERBuildingLayout
{
    // Derived game-grid planning data only. No animals, pathfinding, species
    // requirements, welfare or production ownership are inferred here.
    struct FAnimalPen
    {
        FCell Id;
        std::vector<FCell> Tiles;
        std::size_t OpenEdges=0,Fences=0,Gates=0,ClosedGates=0,FreeTiles=0;
        bool IsEnclosed() const {return !Tiles.empty() && OpenEdges==0;}
        bool IsReady() const {return IsEnclosed() && Gates>0 && ClosedGates==Gates && FreeTiles>0;}
        double AreaSquareMeters() const {return Tiles.size()*9.0;}
    };
    inline bool BlocksPenEdge(const FOccupancy& Layout,const FClosedDoors& Closed,FCell Tile,ESide Side)
    {
        EEdgePart Part;
        if(!Layout.TryGetEdge(Tile,Side,Part)) return false;
        if(Part==EEdgePart::Wall || Part==EEdgePart::Fence) return true;
        FWallKey Key;
        return (Part==EEdgePart::DoorFrame || Part==EEdgePart::GateFrame) &&
            TryWallKey(Tile,Side,Key) && Closed.count(Key)!=0;
    }
    inline bool TryAnalyzeAnimalPens(const FOccupancySnapshot& S,const FClosedDoors& Closed,
        const FFurnishings& Furniture,std::vector<FAnimalPen>& Out)
    {
        if(!ValidateFurnishings(S,Furniture)) return false;
        FOccupancy Layout;
        std::vector<FBox> Panels;
        if(Layout.Restore(S)!=ERestoreResult::Success || !TryDoorGeometry(S,Closed,Panels)) return false;
        std::set<FCell,FCellLess> Free;
        for(const auto C:S.Foundations) if(!Layout.HasRoof(C)) Free.insert(C);
        std::vector<FAnimalPen> Result;
        constexpr ESide Sides[]={ESide::North,ESide::East,ESide::South,ESide::West};
        while(!Free.empty())
        {
            FAnimalPen Pen;
            Pen.Id=*Free.begin();Pen.Tiles.push_back(Pen.Id);Free.erase(Pen.Id);
            for(std::size_t I=0;I<Pen.Tiles.size();++I)
                for(auto Side:Sides)
                {
                    if(BlocksPenEdge(Layout,Closed,Pen.Tiles[I],Side)) continue;
                    FCell Neighbor;
                    if(TryAdjacent(Pen.Tiles[I],Side,Neighbor) && Free.erase(Neighbor))
                        Pen.Tiles.push_back(Neighbor);
                }
            const std::set<FCell,FCellLess> Region(Pen.Tiles.begin(),Pen.Tiles.end());
            for(const auto C:Pen.Tiles)
            {
                if(!Furniture.count(C)) ++Pen.FreeTiles;
                for(auto Side:Sides)
                {
                    FCell Neighbor;
                    if(TryAdjacent(C,Side,Neighbor) && Region.count(Neighbor)) continue;
                    EEdgePart Part;
                    const bool Blocked=BlocksPenEdge(Layout,Closed,C,Side);
                    if(!Blocked) ++Pen.OpenEdges;
                    if(Layout.TryGetEdge(C,Side,Part))
                    {
                        if(Part==EEdgePart::Fence) ++Pen.Fences;
                        if(Part==EEdgePart::GateFrame)
                        {++Pen.Gates;if(Blocked) ++Pen.ClosedGates;}
                    }
                }
            }
            if(Pen.Fences>0 || Pen.Gates>0)
            {
                std::sort(Pen.Tiles.begin(),Pen.Tiles.end(),FCellLess{});
                Result.push_back(std::move(Pen));
            }
        }
        Out.swap(Result);return true;
    }
}
