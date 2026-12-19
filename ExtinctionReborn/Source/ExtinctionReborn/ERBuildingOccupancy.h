#pragma once

#include "ERBuildingLayout.h"
#include <cstddef>
#include <map>
#include <set>

namespace ERBuildingLayout
{
    enum class EEdgePart : std::uint8_t { Wall, DoorFrame, WindowFrame };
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

    // Ground-floor occupancy only. The caller owns actor spawning, costs,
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
                (Part!=EEdgePart::Wall && Part!=EEdgePart::DoorFrame && Part!=EEdgePart::WindowFrame))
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

        EPlacementResult RemoveEdge(FCell Cell, ESide Side)
        {
            FWallKey Key;
            if (!TryWallKey(Cell,Side,Key)) return EPlacementResult::Invalid;
            return Edges.erase(Key)==1 ? EPlacementResult::Success : EPlacementResult::Missing;
        }

        // Refuse to remove the last foundation supporting any incident edge.
        // Can remove a foundation if another foundation supports every incident edge.
        EPlacementResult RemoveFoundation(FCell Cell)
        {
            if (!IsValid(Cell)) return EPlacementResult::Invalid;
            if (!HasFoundation(Cell)) return EPlacementResult::Missing;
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

    private:
        std::set<FCell,FCellLess> Foundations;
        std::map<FWallKey,EEdgePart,FWallKeyLess> Edges;
    };
}
