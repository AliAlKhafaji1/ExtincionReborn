#pragma once
#include "ERBuildingFurnishings.h"
#include <algorithm>

namespace ERBuildingLayout
{
    constexpr int SolarOutput=2; // abstract game power units per unroofed panel
    constexpr int LampDemand=1;
    struct FUtilityGroup
    {
        FCell Id;
        int PowerAvailable=0,PowerDemand=0,WaterCapacity=0,WaterStored=0,Planters=0,MaturePlanters=0;
        std::set<FCell,FCellLess> TankCells,PlanterCells;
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
                    if(F->second.Kind==EFurniture::WaterTank)
                    {
                        Group.WaterCapacity+=TankCapacity;Group.WaterStored+=F->second.Water;Group.TankCells.insert(C);
                    }
                    if(F->second.Kind==EFurniture::Planter)
                    {
                        ++Group.Planters;Group.PlanterCells.insert(C);
                        if(F->second.Growth==MatureGrowth) ++Group.MaturePlanters;
                    }
                }
                for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
                {
                    FCell Neighbor;
                    if(TryConnectedFoundation(Layout,Furniture,C,Side,Neighbor) && Unvisited.erase(Neighbor)) Queue.push_back(Neighbor);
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

    constexpr int TestRainGain=20;
    constexpr int TestPlanterDemand=10;
    constexpr int TestHarvestYield=3;
    struct FWaterStep { int Collected=0,Consumed=0,Grown=0; };
    // A single explicit abstract test pulse. No real-time weather, crop species,
    // seeds or physical pipes. Rain fills exposed tanks, then available water
    // is allocated to immature planters in deterministic cell order.
    inline bool TryAdvanceWater(const FOccupancySnapshot& S,FFurnishings& Furniture,bool Rain,FWaterStep& Out)
    {
        std::vector<FUtilityGroup> Groups;
        if(!TryAnalyzeUtilities(S,Furniture,false,Groups)) return false;
        FOccupancy Layout;
        if(Layout.Restore(S)!=ERestoreResult::Success) return false;
        FFurnishings Candidate=Furniture;
        FWaterStep Step;
        for(const auto& Group:Groups)
        {
            int Available=0;
            for(const auto& Cell:Group.TankCells)
            {
                auto& Tank=Candidate.at(Cell);
                if(Rain && !Layout.HasRoof(Cell))
                {
                    const int Gain=std::min(TestRainGain,TankCapacity-Tank.Water);
                    Tank.Water+=Gain;Step.Collected+=Gain;
                }
                Available+=Tank.Water;
            }
            for(const auto& Cell:Group.PlanterCells)
            {
                auto& Plant=Candidate.at(Cell);
                if(Plant.Growth>=MatureGrowth || Available<TestPlanterDemand) continue;
                int Remaining=TestPlanterDemand;
                for(const auto& TankCell:Group.TankCells)
                {
                    auto& Tank=Candidate.at(TankCell);
                    const int Take=std::min(Remaining,Tank.Water);
                    Tank.Water-=Take;Remaining-=Take;
                    if(!Remaining) break;
                }
                Available-=TestPlanterDemand;
                ++Plant.Growth;++Step.Grown;Step.Consumed+=TestPlanterDemand;
            }
        }
        Furniture.swap(Candidate);Out=Step;return true;
    }
    template<class TCredit>
    bool TryHarvestPlanter(FFurnishings& Furniture,FCell Cell,TCredit&& Credit)
    {
        auto It=Furniture.find(Cell);
        if(It==Furniture.end() || It->second.Kind!=EFurniture::Planter || It->second.Growth!=MatureGrowth) return false;
        if(!Credit(TestHarvestYield)) return false;
        It->second.Growth=0;
        return true;
    }
}
