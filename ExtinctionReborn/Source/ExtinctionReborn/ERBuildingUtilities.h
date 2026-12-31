#pragma once
#include "ERBuildingFurnishings.h"
#include "ERBuildingDoors.h"
#include "ERBuildingRestore.h"
#include <algorithm>

namespace ERBuildingLayout
{
    constexpr int SolarOutput=2; // abstract game power units per unroofed panel
    constexpr int LampDemand=1;
    constexpr int GeneratorOutput=3;
    constexpr int GeneratorRechargeCost=3;
    constexpr int UtilityLinkCost=2; // abstract game Wood
    enum class EUtilityChannel : std::uint8_t { Power, Water };
    struct FUtilityNetwork
    {
        bool Explicit=false;
        FClosedDoors Links; // shared in legacy explicit mode, power in separate mode
        bool Separate=false;
        FClosedDoors WaterLinks; // canonical foundation edge keys, separate mode only
    };
    inline bool TryUtilityBanks(const FWallKey& Key,FCell& A,FCell& B)
    {
        if(Key.Axis!=EAxis::AlongX && Key.Axis!=EAxis::AlongY) return false;
        if(!IsValid(Key.Cell)) return false;
        A=Key.Cell;
        return TryAdjacent(A,Key.Axis==EAxis::AlongX?ESide::North:ESide::East,B);
    }
    inline bool ValidateUtilityNetwork(const FOccupancySnapshot& S,const FUtilityNetwork& Network)
    {
        if(!Network.Explicit && (!Network.Links.empty() || Network.Separate)) return false;
        if(!Network.Separate && !Network.WaterLinks.empty()) return false;
        if(Network.Links.size()>MaxIsolatedSavePieces ||
            Network.WaterLinks.size()>MaxIsolatedSavePieces-Network.Links.size()) return false;
        FOccupancy Layout;
        if(Layout.Restore(S)!=ERestoreResult::Success) return false;
        for(const auto* Links:{&Network.Links,&Network.WaterLinks}) for(const auto& Key:*Links)
        {
            FCell A,B;
            if(!TryUtilityBanks(Key,A,B) || !Layout.HasFoundation(A) || !Layout.HasFoundation(B)) return false;
        }
        return true;
    }
    inline bool TryUtilityNeighbor(const FOccupancy& Layout,const FFurnishings& Furniture,
        const FUtilityNetwork& Network,FCell C,ESide Side,FCell& Neighbor,EUtilityChannel Channel=EUtilityChannel::Power)
    {
        if(!Network.Explicit) return TryConnectedFoundation(Layout,Furniture,C,Side,Neighbor);
        FWallKey Key;
        const auto& Links=Network.Separate && Channel==EUtilityChannel::Water?Network.WaterLinks:Network.Links;
        return TryWallKey(C,Side,Key) && Links.count(Key)!=0 &&
            TryAdjacent(C,Side,Neighbor) && Layout.HasFoundation(Neighbor);
    }
    enum class EUtilityLinkStatus : std::uint8_t {Success,Invalid,Unsupported,Duplicate,Missing,InsufficientWood,StageRejected,PaymentRejected};
    template<class TStage,class TDiscard,class TDebit,class TPublish>
    EUtilityLinkStatus CommitUtilityLink(const FOccupancySnapshot& S,FUtilityNetwork& Network,
        const FBuildRequest& R,int Wood,TStage&& Stage,TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish,
        EUtilityChannel Channel=EUtilityChannel::Power)
    {
        if((Channel!=EUtilityChannel::Power && Channel!=EUtilityChannel::Water) ||
            (Channel==EUtilityChannel::Water && !Network.Separate) || !Network.Explicit || R.Part!=EBuildPart::Wall || !ValidateUtilityNetwork(S,Network)) return EUtilityLinkStatus::Invalid;
        FResolvedPlacement P;FWallKey Key;
        if(ResolvePlacement(R,P)!=EBuildStatus::Success || !TryWallKey(P.Cell,P.Side,Key)) return EUtilityLinkStatus::Invalid;
        FCell A,B;FOccupancy Layout;
        if(!TryUtilityBanks(Key,A,B) || Layout.Restore(S)!=ERestoreResult::Success ||
            !Layout.HasFoundation(A) || !Layout.HasFoundation(B)) return EUtilityLinkStatus::Unsupported;
        auto Candidate=Network;
        auto& Links=Channel==EUtilityChannel::Water?Candidate.WaterLinks:Candidate.Links;
        const int Cost=R.Action==EBuildAction::Place?UtilityLinkCost:0;
        if(R.Action==EBuildAction::Place)
        {
            if(Links.count(Key)) return EUtilityLinkStatus::Duplicate;
            if(Wood<Cost) return EUtilityLinkStatus::InsufficientWood;
            Links.insert(Key);
        }
        else if(R.Action==EBuildAction::Remove)
        {
            if(!Links.erase(Key)) return EUtilityLinkStatus::Missing;
        }
        else return EUtilityLinkStatus::Invalid;
        if(!ValidateUtilityNetwork(S,Candidate) || !Stage(Candidate)){Discard();return EUtilityLinkStatus::StageRejected;}
        if(Cost && !Debit(Cost)){Discard();return EUtilityLinkStatus::PaymentRejected;}
        Network=std::move(Candidate);Publish();
        return EUtilityLinkStatus::Success;
    }
    struct FUtilityGroup
    {
        FCell Id;
        int PowerAvailable=0,PowerDemand=0,SolarAvailable=0,GeneratorCharge=0,WaterCapacity=0,WaterStored=0,Planters=0,MaturePlanters=0,Greenhouses=0,MatureGreenhouses=0;
        std::set<FCell,FCellLess> TankCells,PlanterCells,ChargedGenerators;
        std::set<FCell,FCellLess> PoweredLamps;
    };
    // Analyze one graph. Shared/automatic mode retains one combined group per component.
    inline void AppendUtilityGroups(const FOccupancySnapshot& S,const FFurnishings& Furniture,
        const FOccupancy& Layout,bool Sunlight,const FUtilityNetwork& Network,EUtilityChannel Channel,
        std::vector<FUtilityGroup>& Result)
    {
        const bool Power=!Network.Separate || Channel==EUtilityChannel::Power;
        const bool Water=!Network.Separate || Channel==EUtilityChannel::Water;
        std::set<FCell,FCellLess> Unvisited(S.Foundations.begin(),S.Foundations.end());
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
                    if(Power && F->second.Kind==EFurniture::SolarPanel && Sunlight && !Layout.HasRoof(C))
                    {Group.PowerAvailable+=SolarOutput;Group.SolarAvailable+=SolarOutput;}
                    if(Power && F->second.Kind==EFurniture::Generator)
                    {
                        Group.GeneratorCharge+=F->second.Charge;
                        if(F->second.Charge>0)
                        {Group.PowerAvailable+=GeneratorOutput;Group.ChargedGenerators.insert(C);}
                    }
                    if(Power && F->second.Kind==EFurniture::Lamp) {Group.PowerDemand+=LampDemand;Lamps.insert(C);}
                    if(Water && F->second.Kind==EFurniture::WaterTank)
                    {
                        Group.WaterCapacity+=TankCapacity;Group.WaterStored+=F->second.Water;Group.TankCells.insert(C);
                    }
                    if(Water && IsGrowingFurniture(F->second.Kind))
                    {
                        ++Group.Planters;Group.PlanterCells.insert(C);
                        if(F->second.Growth==MatureGrowth) ++Group.MaturePlanters;
                        if(F->second.Kind==EFurniture::Greenhouse)
                        {++Group.Greenhouses;if(F->second.Growth==MatureGrowth) ++Group.MatureGreenhouses;}
                    }
                }
                for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
                {
                    FCell Neighbor;
                    if(TryUtilityNeighbor(Layout,Furniture,Network,C,Side,Neighbor,Channel) && Unvisited.erase(Neighbor)) Queue.push_back(Neighbor);
                }
            }
            int Remaining=Group.PowerAvailable;
            for(const auto C:Lamps)
                if(Remaining>=LampDemand){Group.PoweredLamps.insert(C);Remaining-=LampDemand;}
            Result.push_back(Group);
        }
    }
    inline bool TryAnalyzeUtilities(const FOccupancySnapshot& S,const FFurnishings& Furniture,
        bool Sunlight,std::vector<FUtilityGroup>& Out,const FUtilityNetwork& Network={})
    {
        if(!ValidateFurnishings(S,Furniture) || !ValidateUtilityNetwork(S,Network)) return false;
        FOccupancy Layout;
        if(Layout.Restore(S)!=ERestoreResult::Success) return false;
        std::vector<FUtilityGroup> Result;
        AppendUtilityGroups(S,Furniture,Layout,Sunlight,Network,EUtilityChannel::Power,Result);
        if(Network.Separate) AppendUtilityGroups(S,Furniture,Layout,Sunlight,Network,EUtilityChannel::Water,Result);
        Out.swap(Result);return true;
    }

    // Abstract test economy: one charged unit costs in-game wood. No real
    // energy/fuel specifications or continuous time simulation.
    enum class EGeneratorStatus : std::uint8_t {Success,Invalid,Missing,Full,InsufficientWood,StageRejected,PaymentRejected};
    template<class TStage,class TDiscard,class TDebit,class TPublish>
    EGeneratorStatus CommitGeneratorCharge(const FOccupancySnapshot& S,FFurnishings& Furniture,FCell Cell,
        int Wood,TStage&& Stage,TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish)
    {
        if(!ValidateFurnishings(S,Furniture) || !IsValid(Cell)) return EGeneratorStatus::Invalid;
        auto It=Furniture.find(Cell);
        if(It==Furniture.end() || It->second.Kind!=EFurniture::Generator) return EGeneratorStatus::Missing;
        if(It->second.Charge>=GeneratorChargeCapacity) return EGeneratorStatus::Full;
        if(Wood<GeneratorRechargeCost) return EGeneratorStatus::InsufficientWood;
        FFurnishings Candidate=Furniture;
        ++Candidate.at(Cell).Charge;
        if(!Stage(Candidate)){Discard();return EGeneratorStatus::StageRejected;}
        if(!Debit(GeneratorRechargeCost)){Discard();return EGeneratorStatus::PaymentRejected;}
        Furniture.swap(Candidate);Publish();
        return EGeneratorStatus::Success;
    }
    struct FPowerStep {int ChargeUsed=0,PoweredBefore=0,PoweredAfter=0;};
    inline bool PreparePowerStep(const FOccupancySnapshot& S,const FFurnishings& Furniture,bool Sunlight,
        FFurnishings& Out,FPowerStep& StepOut,const FUtilityNetwork& Network={})
    {
        std::vector<FUtilityGroup> Groups;
        if(!TryAnalyzeUtilities(S,Furniture,Sunlight,Groups,Network)) return false;
        FFurnishings Candidate=Furniture;
        FPowerStep Step;
        for(const auto& Group:Groups)
        {
            Step.PoweredBefore+=static_cast<int>(Group.PoweredLamps.size());
            int Needed=std::max(0,Group.PowerDemand-Group.SolarAvailable);
            for(const auto& C:Group.ChargedGenerators)
            {
                if(Needed<=0) break;
                --Candidate.at(C).Charge;++Step.ChargeUsed;Needed-=GeneratorOutput;
            }
        }
        if(!TryAnalyzeUtilities(S,Candidate,Sunlight,Groups,Network)) return false;
        for(const auto& Group:Groups) Step.PoweredAfter+=static_cast<int>(Group.PoweredLamps.size());
        Out.swap(Candidate);StepOut=Step;return true;
    }

    constexpr int TestRainGain=20;
    constexpr int TestPlanterDemand=10;
    constexpr int TestGreenhouseDemand=6;
    constexpr int TestHarvestYield=3;
    struct FWaterStep { int Collected=0,Consumed=0,Grown=0,GreenhousesGrown=0; };
    // A single explicit abstract test pulse. No real-time weather, crop species,
    // seeds or physical pipes. Rain fills exposed tanks, then available water
    // is allocated to immature planters in deterministic cell order.
    inline bool TryAdvanceWater(const FOccupancySnapshot& S,FFurnishings& Furniture,bool Rain,FWaterStep& Out,const FUtilityNetwork& Network={},bool Sunlight=true)
    {
        std::vector<FUtilityGroup> Groups;
        if(!TryAnalyzeUtilities(S,Furniture,false,Groups,Network)) return false;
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
                const bool Greenhouse=Plant.Kind==EFurniture::Greenhouse;
                const int Demand=Greenhouse?TestGreenhouseDemand:TestPlanterDemand;
                if(Plant.Growth>=MatureGrowth || (Greenhouse && !Sunlight) || Available<Demand) continue;
                int Remaining=Demand;
                for(const auto& TankCell:Group.TankCells)
                {
                    auto& Tank=Candidate.at(TankCell);
                    const int Take=std::min(Remaining,Tank.Water);
                    Tank.Water-=Take;Remaining-=Take;
                    if(!Remaining) break;
                }
                Available-=Demand;
                ++Plant.Growth;++Step.Grown;Step.Consumed+=Demand;
                if(Greenhouse) ++Step.GreenhousesGrown;
            }
        }
        Furniture.swap(Candidate);Out=Step;return true;
    }
    template<class TCredit>
    bool TryHarvestPlanter(FFurnishings& Furniture,FCell Cell,TCredit&& Credit)
    {
        auto It=Furniture.find(Cell);
        if(It==Furniture.end() || !IsGrowingFurniture(It->second.Kind) || It->second.Growth!=MatureGrowth) return false;
        if(!Credit(TestHarvestYield)) return false;
        It->second.Growth=0;
        return true;
    }
}
