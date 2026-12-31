#pragma once

#include "ERBuildingGeometry.h"

namespace ERBuildingLayout
{
    constexpr double BuildReachCm = 520.0;

    enum class EBuildPart : std::uint8_t { Foundation, Wall, DoorFrame, WindowFrame, Roof, Fence, GateFrame };
    enum class EBuildAction : std::uint8_t { Place, Remove };
    enum class EBuildStatus : std::uint8_t
    {
        Success, Invalid, NoSnap, OutOfReach, Occupied, Unsupported, Missing, WouldRemoveSupport
    };

    struct FPoint3 { double X=0, Y=0, Z=0; };
    struct FBuildRequest
    {
        EBuildPart Part = EBuildPart::Foundation;
        EBuildAction Action = EBuildAction::Place;
        FPoint3 Source; // local build-grid coordinates in cm
        FPoint3 Target; // projected cursor/hit position in the same coordinates
    };
    struct FResolvedPlacement
    {
        FCell Cell;
        ESide Side = ESide::North;
        FPoint3 Anchor;
    };

    inline bool Finite(FPoint3 P)
    { return std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z); }

    inline bool Within(FPoint3 A, FPoint3 B, double Radius)
    {
        // hypot avoids overflow for arbitrary finite input.
        return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z) <= Radius;
    }

    inline bool IsEdgePart(EBuildPart Part)
    { return Part==EBuildPart::Wall || Part==EBuildPart::DoorFrame || Part==EBuildPart::WindowFrame || Part==EBuildPart::Fence || Part==EBuildPart::GateFrame; }

    inline EEdgePart EdgePart(EBuildPart Part)
    {
        if (Part==EBuildPart::DoorFrame) return EEdgePart::DoorFrame;
        if (Part==EBuildPart::WindowFrame) return EEdgePart::WindowFrame;
        if (Part==EBuildPart::Fence) return EEdgePart::Fence;
        if (Part==EBuildPart::GateFrame) return EEdgePart::GateFrame;
        return EEdgePart::Wall;
    }

    inline EBuildPart BuildPart(EEdgePart Part)
    {
        switch(Part)
        {
        case EEdgePart::DoorFrame: return EBuildPart::DoorFrame;
        case EEdgePart::WindowFrame: return EBuildPart::WindowFrame;
        case EEdgePart::Fence: return EBuildPart::Fence;
        case EEdgePart::GateFrame: return EBuildPart::GateFrame;
        default: return EBuildPart::Wall;
        }
    }

    // Midpoint snapping for a canonical edge, including the minimum-grid boundary.
    // Horizontal and vertical edge midpoints are more than 2*SnapRadius apart.
    inline bool TryResolveEdge(FPoint3 Target, FResolvedPlacement& Out)
    {
        if (!Finite(Target)) return false;
        for (const EAxis Axis : {EAxis::AlongX,EAxis::AlongY})
        {
            const bool AlongX=Axis==EAxis::AlongX;
            const double GX=std::round(Target.X/CellSizeCm-(AlongX?0.0:0.5));
            const double GY=std::round(Target.Y/CellSizeCm-(AlongX?0.5:0.0));
            if (GX < -MaxCell-(AlongX?0:1) || GX > MaxCell ||
                GY < -MaxCell-(AlongX?1:0) || GY > MaxCell) continue;
            const FPoint3 Anchor{(GX+(AlongX?0.0:0.5))*CellSizeCm,
                                 (GY+(AlongX?0.5:0.0))*CellSizeCm,WallHeightCm*0.5};
            if (!Within(Target,Anchor,SnapRadiusCm)) continue;
            FCell Cell{static_cast<std::int32_t>(GX),static_cast<std::int32_t>(GY)};
            ESide Side=AlongX?ESide::North:ESide::East;
            if (AlongX && Cell.Y==-MaxCell-1) { ++Cell.Y; Side=ESide::South; }
            if (!AlongX && Cell.X==-MaxCell-1) { ++Cell.X; Side=ESide::West; }
            FWallKey Key;
            if (!TryWallKey(Cell,Side,Key)) continue;
            Out={Cell,Side,Anchor};
            return true;
        }
        return false;
    }

    inline EBuildStatus ResolvePlacement(const FBuildRequest& Request, FResolvedPlacement& Out)
    {
        if (!Finite(Request.Source) || !Finite(Request.Target) ||
            (Request.Action!=EBuildAction::Place && Request.Action!=EBuildAction::Remove) ||
            (Request.Part!=EBuildPart::Foundation && Request.Part!=EBuildPart::Roof && !IsEdgePart(Request.Part)))
            return EBuildStatus::Invalid;

        if (!Within(Request.Source,Request.Target,BuildReachCm)) return EBuildStatus::OutOfReach;
        FResolvedPlacement Candidate;
        if (IsEdgePart(Request.Part))
        {
            if (!TryResolveEdge(Request.Target,Candidate)) return EBuildStatus::NoSnap;
        }
        else
        {
            if (!TrySnap({}, {Request.Target.X,Request.Target.Y}, Candidate.Cell))
                return EBuildStatus::NoSnap;
            Candidate.Anchor={Candidate.Cell.X*CellSizeCm,Candidate.Cell.Y*CellSizeCm,
                              Request.Part==EBuildPart::Roof?WallHeightCm:0.0};
            if (!Within(Request.Target,Candidate.Anchor,SnapRadiusCm)) return EBuildStatus::NoSnap;
        }
        if (!Within(Request.Source,Candidate.Anchor,BuildReachCm)) return EBuildStatus::OutOfReach;
        Out=Candidate;
        return EBuildStatus::Success;
    }

    inline EBuildStatus ToBuildStatus(EPlacementResult Result)
    {
        switch (Result)
        {
        case EPlacementResult::Success: return EBuildStatus::Success;
        case EPlacementResult::Occupied: return EBuildStatus::Occupied;
        case EPlacementResult::Unsupported: return EBuildStatus::Unsupported;
        case EPlacementResult::Missing: return EBuildStatus::Missing;
        case EPlacementResult::WouldRemoveSupport: return EBuildStatus::WouldRemoveSupport;
        default: return EBuildStatus::Invalid;
        }
    }

    // Revalidate the actual request every time; never trust a prior preview.
    // No collision traces, terrain, inventory or actor spawning in this data layer.
    inline EBuildStatus ApplyPlacement(FOccupancy& Layout, const FBuildRequest& Request)
    {
        FResolvedPlacement P;
        const auto Status=ResolvePlacement(Request,P);
        if (Status!=EBuildStatus::Success) return Status;
        const bool Add=Request.Action==EBuildAction::Place;
        if (Request.Part==EBuildPart::Foundation)
            return ToBuildStatus(Add?Layout.AddFoundation(P.Cell):Layout.RemoveFoundation(P.Cell));
        if (Request.Part==EBuildPart::Roof)
            return ToBuildStatus(Add?Layout.AddRoof(P.Cell):Layout.RemoveRoof(P.Cell));
        const auto Kind=EdgePart(Request.Part);
        if (Add) return ToBuildStatus(Layout.AddEdge(P.Cell,P.Side,Kind));
        EEdgePart Actual;
        if (!Layout.TryGetEdge(P.Cell,P.Side,Actual) || Actual!=Kind) return EBuildStatus::Missing;
        return ToBuildStatus(Layout.RemoveEdge(P.Cell,P.Side));
    }

    // Speculative preview is isolated from live state and does not change Out on rejection.
    inline EBuildStatus PreviewPlacement(const FOccupancy& Layout, const FBuildRequest& Request,
                                         FOccupancySnapshot& Out)
    {
        FOccupancy Copy=Layout;
        const auto Result=ApplyPlacement(Copy,Request);
        if (Result==EBuildStatus::Success) Out=Copy.Capture();
        return Result;
    }
}
