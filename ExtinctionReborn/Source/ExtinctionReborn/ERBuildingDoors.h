#pragma once
#include "ERBuildingPlacement.h"

namespace ERBuildingLayout
{
    using FClosedDoors=std::set<FWallKey,FWallKeyLess>;
    constexpr double DoorPanelThicknessCm=8.0;
    constexpr double DoorPanelMarginCm=1.0;

    inline bool TryDoorPanel(const FOccupancySnapshot& Snapshot,const FWallKey& Key,FBox& Out,EEdgePart* OutPart=nullptr)
    {
        for(const auto& Edge:Snapshot.Edges)
        {
            if(!(Edge.Key==Key) || (Edge.Part!=EEdgePart::DoorFrame && Edge.Part!=EEdgePart::GateFrame)) continue;
            const bool AlongX=Key.Axis==EAxis::AlongX;
            if(!AlongX && Key.Axis!=EAxis::AlongY) return false;
            const bool Gate=Edge.Part==EEdgePart::GateFrame;
            const double FullHeight=Gate?FenceHeightCm:DoorHeightCm;
            const double Width=(Gate?GateWidthCm:DoorWidthCm)-2*DoorPanelMarginCm;
            const double Height=FullHeight-2*DoorPanelMarginCm;
            Out={(Key.Cell.X+(AlongX?0.0:0.5))*CellSizeCm,
                (Key.Cell.Y+(AlongX?0.5:0.0))*CellSizeCm,FullHeight/2,
                AlongX?Width:DoorPanelThicknessCm,AlongX?DoorPanelThicknessCm:Width,Height};
            if(OutPart) *OutPart=Edge.Part;
            return true;
        }
        return false;
    }

    inline FClosedDoors RetainExistingDoors(const FOccupancySnapshot& Snapshot,const FClosedDoors& Previous)
    {
        FClosedDoors Result;
        FBox Box;
        for(const auto& Key:Previous) if(TryDoorPanel(Snapshot,Key,Box)) Result.insert(Key);
        return Result;
    }

    inline bool TryDoorGeometry(const FOccupancySnapshot& Snapshot,const FClosedDoors& Closed,std::vector<FBox>& Out)
    {
        FOccupancy Validated;
        if(Validated.Restore(Snapshot)!=ERestoreResult::Success) return false;
        std::vector<FBox> Result;
        for(const auto& Key:Closed)
        {
            FBox Box;
            if(!TryDoorPanel(Snapshot,Key,Box)) return false;
            Result.push_back(Box);
        }
        Out.swap(Result);
        return true;
    }

    // Open by default. Closing checks actual panel occupancy through the adapter.
    // No doors are created or lost, and output is unchanged on failed operation.
    template<class TClear>
    bool PrepareDoorToggle(const FOccupancySnapshot& Snapshot,const FClosedDoors& Closed,
        const FBuildRequest& Request,TClear&& IsClear,FClosedDoors& Out)
    {
        if((Request.Part!=EBuildPart::DoorFrame && Request.Part!=EBuildPart::GateFrame) || Request.Action!=EBuildAction::Place) return false;
        FResolvedPlacement P;
        FWallKey Key;
        if(ResolvePlacement(Request,P)!=EBuildStatus::Success || !TryWallKey(P.Cell,P.Side,Key)) return false;
        std::vector<FBox> Existing;
        if(!TryDoorGeometry(Snapshot,Closed,Existing)) return false;
        FBox Box;
        EEdgePart Actual;
        if(!TryDoorPanel(Snapshot,Key,Box,&Actual) || Actual!=EdgePart(Request.Part)) return false;
        auto Candidate=Closed;
        if(Candidate.erase(Key)==0)
        {
            if(!IsClear(Box)) return false;
            Candidate.insert(Key);
        }
        Out.swap(Candidate);
        return true;
    }
}
