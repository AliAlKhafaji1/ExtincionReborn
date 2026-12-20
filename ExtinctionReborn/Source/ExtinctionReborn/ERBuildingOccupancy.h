#pragma once

#include "ERBuildingLayout.h"
#include <cstddef>
#include <map>
#include <set>
#include <vector>

namespace ERBuildingLayout
{
    enum class EEdgePart : std::uint8_t { Wall = 0, DoorFrame = 1, WindowFrame = 2, Fence = 3, GateFrame = 4 };
    constexpr bool IsRoofSupport(EEdgePart Part)
    { return Part==EEdgePart::Wall || Part==EEdgePart::DoorFrame || Part==EEdgePart::WindowFrame; }
    enum class EPlacementResult : std::uint8_t
    {
        Success, Invalid, Occupied, Unsupported, Missing, WouldRemoveSupport
    };

    struct FCellLess
    {
        constexpr bool operator()(FCell A, FCell B) const noexcept
        { return A.X < B.X || (A.X == B.X && A.Y < B.Y); }
    };

    struct FWallKeyLess
    {
        constexpr bool operator()(const FWallKey& A, const FWallKey& B) const noexcept
        {
            if (FCellLess{}(A.Cell,B.Cell)) return true;
            if (FCellLess{}(B.Cell,A.Cell)) return false;
            return A.Axis < B.Axis;
        }
    };

    // A logical snapshot, not an on-disk format. Keep version and stable enum
    // values when mapping these records to Unreal SaveGame later.
    struct FEdgeRecord
    {
        FWallKey Key;
        EEdgePart Part = EEdgePart::Wall;
    };

    struct FOccupancySnapshot
    {
        static constexpr std::uint32_t CurrentVersion = 3;
        std::uint32_t Version = CurrentVersion;
        std::vector<FCell> Foundations;
        std::vector<FEdgeRecord> Edges;
        std::vector<FCell> Roofs;
    };

    enum class ERestoreResult : std::uint8_t
    {
        Success, UnsupportedVersion, InvalidFoundation, InvalidEdge, InvalidRoof
    };

    // Single-storey occupancy with flat roof tiles. The caller owns actor spawning, costs,
    // collision, height, replication and persistence. No actor is spawned here.
    class FOccupancy
    {
    public:
        bool HasFoundation(FCell Cell) const { return Foundations.count(Cell) != 0; }
        std::size_t FoundationCount() const { return Foundations.size(); }
        std::size_t EdgeCount() const { return Edges.size(); }

        EPlacementResult CheckFoundation(FCell Cell) const
        {
            if (!IsValid(Cell)) return EPlacementResult::Invalid;
            return HasFoundation(Cell) ? EPlacementResult::Occupied : EPlacementResult::Success;
        }

        EPlacementResult AddFoundation(FCell Cell)
        {
            const auto Result=CheckFoundation(Cell);
            if (Result==EPlacementResult::Success) Foundations.insert(Cell);
            return Result;
        }

        bool TryGetEdge(FCell Cell, ESide Side, EEdgePart& Out) const
        {
            FWallKey Key;
            if (!TryWallKey(Cell,Side,Key)) return false;
            const auto It=Edges.find(Key);
            if (It==Edges.end()) return false;
            Out=It->second;
            return true;
        }

        EPlacementResult CheckEdge(FCell Cell, ESide Side, EEdgePart Part) const
        {
            FWallKey Key;
            if (!TryWallKey(Cell,Side,Key) ||
                (!IsRoofSupport(Part) && Part!=EEdgePart::Fence && Part!=EEdgePart::GateFrame))
                return EPlacementResult::Invalid;
            if (Edges.count(Key)!=0) return EPlacementResult::Occupied;
            if (!IsWallSupported(Cell,Side,[this](FCell C){ return HasFoundation(C); }))
                return EPlacementResult::Unsupported;
            return EPlacementResult::Success;
        }

        EPlacementResult AddEdge(FCell Cell, ESide Side, EEdgePart Part)
        {
            const auto Result=CheckEdge(Cell,Side,Part);
            if (Result==EPlacementResult::Success)
            {
                FWallKey Key;
                TryWallKey(Cell,Side,Key);
                Edges.emplace(Key,Part);
            }
            return Result;
        }

        bool HasRoof(FCell Cell) const { return Roofs.count(Cell) != 0; }
        std::size_t RoofCount() const { return Roofs.size(); }

        // Provisional game rule: a roof tile needs its own foundation and at least
        // two incident wall/frame slots. This is not a real structural simulation.
        std::size_t RoofSupportCount(FCell Cell) const
        {
            if (!IsValid(Cell)) return 0;
            std::size_t Count = 0;
            for (const ESide Side : {ESide::North, ESide::East, ESide::South, ESide::West})
            {
                FWallKey Key;
                if (TryWallKey(Cell, Side, Key))
                {
                    const auto It=Edges.find(Key);
                    if(It!=Edges.end() && IsRoofSupport(It->second)) ++Count;
                }
            }
            return Count;
        }

        EPlacementResult CheckRoof(FCell Cell) const
        {
            if (!IsValid(Cell)) return EPlacementResult::Invalid;
            if (HasRoof(Cell)) return EPlacementResult::Occupied;
            if (!HasFoundation(Cell) || RoofSupportCount(Cell) < 2)
                return EPlacementResult::Unsupported;
            return EPlacementResult::Success;
        }

        EPlacementResult AddRoof(FCell Cell)
        {
            const auto Result = CheckRoof(Cell);
            if (Result == EPlacementResult::Success) Roofs.insert(Cell);
            return Result;
        }

        EPlacementResult RemoveRoof(FCell Cell)
        {
            if (!IsValid(Cell)) return EPlacementResult::Invalid;
            return Roofs.erase(Cell) == 1 ? EPlacementResult::Success : EPlacementResult::Missing;
        }

        EPlacementResult RemoveEdge(FCell Cell, ESide Side)
        {
            FWallKey Key;
            if (!TryWallKey(Cell,Side,Key)) return EPlacementResult::Invalid;
            const auto It=Edges.find(Key);
            if (It==Edges.end()) return EPlacementResult::Missing;
            if (IsRoofSupport(It->second) && HasRoof(Cell) && RoofSupportCount(Cell) <= 2)
                return EPlacementResult::WouldRemoveSupport;
            FCell Neighbor;
            if (IsRoofSupport(It->second) && TryAdjacent(Cell, Side, Neighbor) && HasRoof(Neighbor) && RoofSupportCount(Neighbor) <= 2)
                return EPlacementResult::WouldRemoveSupport;
            Edges.erase(Key);
            return EPlacementResult::Success;
        }

        // Refuse to remove the last foundation supporting any incident edge.
        // Can remove a foundation if another foundation supports every incident edge.
        EPlacementResult RemoveFoundation(FCell Cell)
        {
            if (!IsValid(Cell)) return EPlacementResult::Invalid;
            if (!HasFoundation(Cell)) return EPlacementResult::Missing;
            if (HasRoof(Cell)) return EPlacementResult::WouldRemoveSupport;
            const ESide Sides[]={ESide::North,ESide::East,ESide::South,ESide::West};
            for (const ESide Side : Sides)
            {
                FWallKey Key;
                TryWallKey(Cell,Side,Key);
                if (Edges.count(Key)==0) continue;
                FCell Neighbor;
                if (!TryAdjacent(Cell,Side,Neighbor) || !HasFoundation(Neighbor))
                    return EPlacementResult::WouldRemoveSupport;
            }
            Foundations.erase(Cell);
            return EPlacementResult::Success;
        }

        // Ordered containers yield a deterministic snapshot independent of build order.
        FOccupancySnapshot Capture() const
        {
            FOccupancySnapshot Result;
            Result.Foundations.assign(Foundations.begin(), Foundations.end());
            Result.Roofs.assign(Roofs.begin(), Roofs.end());
            Result.Edges.reserve(Edges.size());
            for (const auto& Edge : Edges)
                Result.Edges.push_back({Edge.first, Edge.second});
            return Result;
        }

        // All-or-nothing restoration. Never modify a live layout on bad input.
        ERestoreResult Restore(const FOccupancySnapshot& Snapshot)
        {
            // Version 1 had no roof records. Accept only empty roofs for v1.
            if (Snapshot.Version != FOccupancySnapshot::CurrentVersion && Snapshot.Version != 1 && Snapshot.Version != 2)
                return ERestoreResult::UnsupportedVersion;
            if (Snapshot.Version == 1 && !Snapshot.Roofs.empty())
                return ERestoreResult::InvalidRoof;
            FOccupancy Candidate;
            for (FCell Cell : Snapshot.Foundations)
                if (Candidate.AddFoundation(Cell) != EPlacementResult::Success)
                    return ERestoreResult::InvalidFoundation;
            for (const FEdgeRecord& Record : Snapshot.Edges)
            {
                if(Snapshot.Version<3 && !IsRoofSupport(Record.Part)) return ERestoreResult::InvalidEdge;
                FCell Cell = Record.Key.Cell;
                ESide Side;
                // The minimum boundary has a canonical key one cell outside
                // the permitted grid; resolve from its interior neighbor.
                if (Record.Key.Axis == EAxis::AlongX)
                {
                    if (Cell.Y == -MaxCell - 1) { ++Cell.Y; Side = ESide::South; }
                    else Side = ESide::North;
                }
                else if (Record.Key.Axis == EAxis::AlongY)
                {
                    if (Cell.X == -MaxCell - 1) { ++Cell.X; Side = ESide::West; }
                    else Side = ESide::East;
                }
                else return ERestoreResult::InvalidEdge;
                FWallKey Canonical;
                if (!TryWallKey(Cell, Side, Canonical) || !(Canonical == Record.Key) ||
                    Candidate.AddEdge(Cell, Side, Record.Part) != EPlacementResult::Success)
                    return ERestoreResult::InvalidEdge;
            }
            for (const FCell Cell : Snapshot.Roofs)
                if (Candidate.AddRoof(Cell) != EPlacementResult::Success)
                    return ERestoreResult::InvalidRoof;
            Roofs.swap(Candidate.Roofs);
            Foundations.swap(Candidate.Foundations);
            Edges.swap(Candidate.Edges);
            return ERestoreResult::Success;
        }

    private:
        std::set<FCell,FCellLess> Foundations;
        std::set<FCell,FCellLess> Roofs;
        std::map<FWallKey,EEdgePart,FWallKeyLess> Edges;
    };
}
