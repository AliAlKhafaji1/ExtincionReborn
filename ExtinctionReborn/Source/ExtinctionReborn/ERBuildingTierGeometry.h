#pragma once
#include "ERBuildingDoors.h"
#include "ERBuildingUpgrades.h"

namespace ERBuildingLayout
{
    struct FTierBox { FBox Box; EBuildTier Tier; };
    inline bool TryBuildTierGeometry(const FOccupancySnapshot& Snapshot,const FClosedDoors& Closed,
        const FUpgradeState& Upgrades,std::vector<FTierBox>& Out)
    {
        if(!ValidateUpgrades(Snapshot,Upgrades)) return false;
        FOccupancy Validated;
        if(Validated.Restore(Snapshot)!=ERestoreResult::Success) return false;
        const auto C=Validated.Capture();
        std::vector<FTierBox> Result;
        auto Tier=[&](FPieceKey Key)
        {
            const auto I=Upgrades.find(Key);
            return I==Upgrades.end()?EBuildTier::Wood:I->second;
        };
        for(auto Cell:C.Foundations)
            Result.push_back({{Cell.X*CellSizeCm,Cell.Y*CellSizeCm,-FoundationDepthCm/2,
                CellSizeCm,CellSizeCm,FoundationDepthCm},Tier({EBuildPart::Foundation,Cell})});
        for(const auto& Edge:C.Edges)
        {
            const EBuildPart Part=BuildPart(Edge.Part);
            const auto Material=Tier({Part,Edge.Key.Cell,Edge.Key.Axis});
            std::vector<FBox> Boxes;
            AppendEdgeGeometry(Edge,Boxes);
            for(const auto& Box:Boxes) Result.push_back({Box,Material});
        }
        for(auto Cell:C.Roofs)
            Result.push_back({{Cell.X*CellSizeCm,Cell.Y*CellSizeCm,WallHeightCm+RoofDepthCm/2,
                CellSizeCm,CellSizeCm,RoofDepthCm},Tier({EBuildPart::Roof,Cell})});
        for(const auto& Key:Closed)
        {
            FBox Box;
            EEdgePart Part;
            if(!TryDoorPanel(C,Key,Box,&Part)) return false;
            Result.push_back({Box,Tier({BuildPart(Part),Key.Cell,Key.Axis})});
        }
        Out.swap(Result);
        return true;
    }
}
