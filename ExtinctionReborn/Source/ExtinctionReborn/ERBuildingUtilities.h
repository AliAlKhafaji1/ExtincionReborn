#pragma once
#include "ERBuildingFurnishings.h"

namespace ERBuildingLayout
{
    constexpr int SolarOutput=2; // abstract game power units per unroofed panel
    constexpr int LampDemand=1;
    struct FUtilityGroup
    {
        FCell Id;
        int PowerAvailable=0,PowerDemand=0,WaterCapacity=0,Planters=0;
        std::set<FCell,FCellLess> PoweredLamps;
    };
    // Adjacency of foundation tiles represents the provisional utility network.
    // No wiring, real electrical specifications, fuel, water flow or farming.
    inline bool TryAnalyzeUtilities(const FOccupancySnapshot& S,const FFurnishings& Furniture,
        bool Sunlight,std::vector<FUtilityGroup>& Out)
    {
        if(!ValidateFurnishings(S,Furniture)) return false;
        FOccupancy Layout;
        if(Layout.Restore(S)!=ERestoreResult::Success) return false;
        std::set<FCell,FCellLess> Unvisited(S.Foundations.begin(),S.Foundations.end());
        std::vector<FUtilityGroup> Result;
        while(!Unvisited.empty())
        {
            FUtilityGroup Group; Group.Id=*Unvisited.begin();
            std::vector<FCell> Queue{Group.Id};
            std::set<FCell,FCellLess> Lamps;
            Unvisited.erase(Group.Id);
            for(std::size_t I=0;I<Queue.size();++I)
            {
                const FCell C=Queue[I];
                const auto F=Furniture.find(C);
                if(F!=Furniture.end())
                {
                    if(F->second.Kind==EFurniture::SolarPanel && Sunlight && !Layout.HasRoof(C)) Group.PowerAvailable+=SolarOutput;
                    if(F->second.Kind==EFurniture::Lamp) {Group.PowerDemand+=LampDemand;Lamps.insert(C);}
                    if(F->second.Kind==EFurniture::WaterTank) Group.WaterCapacity+=100;
                    if(F->second.Kind==EFurniture::Planter) ++Group.Planters;
                }
                for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
                {
                    FCell Neighbor;
                    if(TryAdjacent(C,Side,Neighbor) && Unvisited.erase(Neighbor)) Queue.push_back(Neighbor);
                }
            }
            int Remaining=Group.PowerAvailable;
            for(const auto C:Lamps)
                if(Remaining>=LampDemand){Group.PoweredLamps.insert(C);Remaining-=LampDemand;}
            Result.push_back(Group);
        }
        Out.swap(Result);
        return true;
    }
}
