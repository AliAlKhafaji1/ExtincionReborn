#pragma once

#include "ERBuildingOccupancy.h"
#include <vector>

namespace ERBuildingLayout
{
    // Provisional ground-floor metrics in Unreal centimeters. Foundation top is z=0.
    constexpr double FoundationDepthCm = 30.0;
    constexpr double WallHeightCm = 250.0;
    constexpr double RoofDepthCm = 20.0;
    constexpr double WallThicknessCm = 15.0;
    constexpr double DoorWidthCm = 100.0;
    constexpr double DoorHeightCm = 210.0;
    constexpr double WindowWidthCm = 120.0;
    constexpr double WindowSillCm = 90.0;
    constexpr double WindowHeightCm = 100.0;
    constexpr double FenceHeightCm = 150.0;
    constexpr double GateWidthCm = 150.0;

    struct FBox
    {
        double X, Y, Z; // center
        double SizeX, SizeY, SizeZ; // full extents, not half extents
    };

    // Canonical edge lies halfway between centers, including outside boundary keys.
    // Box local axes are grid axes; vertical opening is represented by absent geometry.
    inline void AppendEdgeGeometry(const FEdgeRecord& Edge, std::vector<FBox>& Boxes)
    {
        const bool AlongX = Edge.Key.Axis == EAxis::AlongX;
        const double X = (Edge.Key.Cell.X + (AlongX ? 0.0 : 0.5)) * CellSizeCm;
        const double Y = (Edge.Key.Cell.Y + (AlongX ? 0.5 : 0.0)) * CellSizeCm;

        const auto Strip = [&](double Start, double End, double Bottom, double Top)
        {
            const double Offset = (Start + End) * 0.5;
            const double Length = End - Start;
            Boxes.push_back({X + (AlongX ? Offset : 0.0),
                             Y + (AlongX ? 0.0 : Offset),
                             (Bottom + Top) * 0.5,
                             AlongX ? Length : WallThicknessCm,
                             AlongX ? WallThicknessCm : Length,
                             Top - Bottom});
        };

        const double Half = CellSizeCm * 0.5;
        if (Edge.Part == EEdgePart::Wall)
        {
            Strip(-Half, Half, 0.0, WallHeightCm);
            return;
        }
        if(Edge.Part==EEdgePart::Fence)
        {
            Strip(-Half,Half,0.0,FenceHeightCm);
            return;
        }
        if(Edge.Part==EEdgePart::GateFrame)
        {
            Strip(-Half,-GateWidthCm/2,0.0,FenceHeightCm);
            Strip(GateWidthCm/2,Half,0.0,FenceHeightCm);
            return;
        }
        const bool Door = Edge.Part == EEdgePart::DoorFrame;
        const double HalfOpening = (Door ? DoorWidthCm : WindowWidthCm) * 0.5;
        const double Bottom = Door ? 0.0 : WindowSillCm;
        const double Top = Door ? DoorHeightCm : WindowSillCm + WindowHeightCm;

        Strip(-Half, -HalfOpening, 0.0, WallHeightCm);
        Strip(HalfOpening, Half, 0.0, WallHeightCm);
        Strip(-HalfOpening, HalfOpening, Top, WallHeightCm);
        if (!Door) Strip(-HalfOpening, HalfOpening, 0.0, Bottom);
    }

    // Only validated occupancy reaches the geometry builder; no partial output on failure.
    // This is a uniform-elevation visual prototype, not a terrain or collision validator.
    inline bool TryBuildGeometry(const FOccupancySnapshot& Snapshot, std::vector<FBox>& Out)
    {
        FOccupancy Validated;
        if (Validated.Restore(Snapshot) != ERestoreResult::Success) return false;
        const auto Canonical = Validated.Capture();
        std::vector<FBox> Result;
        for (const FCell Cell : Canonical.Foundations)
            Result.push_back({Cell.X * CellSizeCm, Cell.Y * CellSizeCm,
                              -FoundationDepthCm * 0.5,
                              CellSizeCm, CellSizeCm, FoundationDepthCm});
        for (const FEdgeRecord& Edge : Canonical.Edges)
            AppendEdgeGeometry(Edge, Result);
        for (const FCell Cell : Canonical.Roofs)
            Result.push_back({Cell.X * CellSizeCm, Cell.Y * CellSizeCm,
                              WallHeightCm + RoofDepthCm * 0.5,
                              CellSizeCm, CellSizeCm, RoofDepthCm});
        Out.swap(Result);
        return true;
    }

    // Shared deterministic test layout: four foundation tiles and eight exterior edges.
    inline FOccupancySnapshot MakeDemoHouse(bool WithRoof = false)
    {
        FOccupancy House;
        for (int X = 0; X < 2; ++X)
            for (int Y = 0; Y < 2; ++Y)
                House.AddFoundation({X, Y});
        for (int I = 0; I < 2; ++I)
        {
            House.AddEdge({I, 1}, ESide::North, EEdgePart::Wall);
            House.AddEdge({I, 0}, ESide::South, I == 0 ? EEdgePart::DoorFrame : EEdgePart::Wall);
            House.AddEdge({0, I}, ESide::West, EEdgePart::Wall);
            House.AddEdge({1, I}, ESide::East, I == 1 ? EEdgePart::WindowFrame : EEdgePart::Wall);
        }
        if (WithRoof)
            for (int X = 0; X < 2; ++X)
                for (int Y = 0; Y < 2; ++Y)
                    House.AddRoof({X, Y});
        return House.Capture();
    }
}
