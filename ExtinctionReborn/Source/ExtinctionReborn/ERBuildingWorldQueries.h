#pragma once

#include "ERBuildingTransaction.h"

namespace ERBuildingLayout
{
    constexpr double ClearanceInsetCm=1.0;
    constexpr double GroundTraceHalfSpanCm=60.0;

    struct FGroundTrace
    {
        FPoint3 Start;
        FPoint3 End;
    };
    struct FBuildQueryPlan
    {
        FResolvedPlacement Resolved;
        std::vector<FBox> ClearanceBoxes;
        std::vector<FGroundTrace> GroundTraces;
    };

    // Plan exact solid-piece queries; do not fill the empty part of a doorway/window.
    // Foundation bottom is trimmed by the accepted terrain tolerance so the allowed
    // ground penetration is not misidentified as an obstruction. This intentionally
    // leaves that small contact band untested for other obstacles in the prototype.
    inline bool TryMakeWorldQueryPlan(const FBuildRequest& Request,FBuildQueryPlan& Out)
    {
        if(Request.Action!=EBuildAction::Place) return false;
        FBuildQueryPlan Plan;
        if(ResolvePlacement(Request,Plan.Resolved)!=EBuildStatus::Success) return false;
        const auto& P=Plan.Resolved;
        std::vector<FBox> Solid;
        if(Request.Part==EBuildPart::Foundation)
        {
            Solid.push_back({P.Anchor.X,P.Anchor.Y,-FoundationDepthCm/2,
                CellSizeCm,CellSizeCm,FoundationDepthCm});
            for(const auto& Point:FoundationGroundPoints(P))
                Plan.GroundTraces.push_back({{Point.X,Point.Y,Point.Z+GroundTraceHalfSpanCm},
                    {Point.X,Point.Y,Point.Z-GroundTraceHalfSpanCm}});
        }
        else if(Request.Part==EBuildPart::Roof)
            Solid.push_back({P.Anchor.X,P.Anchor.Y,WallHeightCm+RoofDepthCm/2,
                CellSizeCm,CellSizeCm,RoofDepthCm});
        else
        {
            FWallKey Key;
            if(!TryWallKey(P.Cell,P.Side,Key)) return false;
            AppendEdgeGeometry({Key,EdgePart(Request.Part)},Solid);
        }
        for(auto Box:Solid)
        {
            Box.SizeX-=2*ClearanceInsetCm;
            Box.SizeY-=2*ClearanceInsetCm;
            Box.SizeZ-=2*ClearanceInsetCm;
            if(Request.Part==EBuildPart::Foundation)
            {
                Box.Z+=GroundToleranceCm/2;
                Box.SizeZ-=GroundToleranceCm;
            }
            if(Box.SizeX<=0 || Box.SizeY<=0 || Box.SizeZ<=0) return false;
            Plan.ClearanceBoxes.push_back(Box);
        }
        Out=std::move(Plan);
        return true;
    }
}
