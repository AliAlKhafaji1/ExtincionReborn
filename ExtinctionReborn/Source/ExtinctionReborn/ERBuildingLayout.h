#pragma once

// Pure C++ grid and edge rules; no world mutation, asset loading, or inventory access.
// The existing local ERFoundation actor can call these rules after reconciliation.
#include <cmath>
#include <cstdint>

namespace ERBuildingLayout
{
    constexpr double CellSizeCm = 300.0;
    constexpr double SnapRadiusCm = 80.0;
    constexpr std::int32_t MaxCell = 65536;

    struct FCell
    {
        std::int32_t X = 0;
        std::int32_t Y = 0;
        constexpr bool operator==(const FCell& Rhs) const noexcept
        { return X == Rhs.X && Y == Rhs.Y; }
    };

    struct FPoint
    {
        double X = 0.0;
        double Y = 0.0;
    };

    enum class ESide : std::uint8_t { North, East, South, West };
    enum class EAxis : std::uint8_t { AlongX, AlongY };

    // Canonical edge: X and Y index the lower/left adjacent cell.
    // AlongX separates (X,Y) and (X,Y+1); AlongY separates (X,Y) and (X+1,Y).
    struct FWallKey
    {
        FCell Cell;
        EAxis Axis = EAxis::AlongX;
        constexpr bool operator==(const FWallKey& Rhs) const noexcept
        { return Cell == Rhs.Cell && Axis == Rhs.Axis; }
    };

    constexpr bool IsValid(FCell Cell) noexcept
    {
        return Cell.X >= -MaxCell && Cell.X <= MaxCell &&
               Cell.Y >= -MaxCell && Cell.Y <= MaxCell;
    }

    inline bool TryCenter(FPoint Origin, FCell Cell, FPoint& Out) noexcept
    {
        if (!IsValid(Cell) || !std::isfinite(Origin.X) || !std::isfinite(Origin.Y))
            return false;
        const FPoint Candidate{Origin.X + static_cast<double>(Cell.X) * CellSizeCm,
                               Origin.Y + static_cast<double>(Cell.Y) * CellSizeCm};
        if (!std::isfinite(Candidate.X) || !std::isfinite(Candidate.Y)) return false;
        Out = Candidate;
        return true;
    }

    // Only snap if within a circular horizontal tolerance. Never mutate Out on failure.
    inline bool TrySnap(FPoint Origin, FPoint Target, FCell& Out) noexcept
    {
        if (!std::isfinite(Origin.X) || !std::isfinite(Origin.Y) ||
            !std::isfinite(Target.X) || !std::isfinite(Target.Y)) return false;
        const double DX = Target.X - Origin.X;
        const double DY = Target.Y - Origin.Y;
        const double GX = std::round(DX / CellSizeCm);
        const double GY = std::round(DY / CellSizeCm);
        if (!std::isfinite(GX) || !std::isfinite(GY) ||
            GX < -MaxCell || GX > MaxCell || GY < -MaxCell || GY > MaxCell) return false;
        const double EX = DX - GX * CellSizeCm;
        const double EY = DY - GY * CellSizeCm;
        if (EX * EX + EY * EY > SnapRadiusCm * SnapRadiusCm) return false;
        Out = {static_cast<std::int32_t>(GX), static_cast<std::int32_t>(GY)};
        return true;
    }

    constexpr bool TryAdjacent(FCell Cell, ESide Side, FCell& Out) noexcept
    {
        if (!IsValid(Cell)) return false;
        FCell Candidate = Cell;
        switch (Side)
        {
        case ESide::North: ++Candidate.Y; break;
        case ESide::East:  ++Candidate.X; break;
        case ESide::South: --Candidate.Y; break;
        case ESide::West:  --Candidate.X; break;
        default: return false;
        }
        if (!IsValid(Candidate)) return false;
        Out = Candidate;
        return true;
    }

    // Opposite sides of neighboring foundations resolve to the SAME wall key.
    // Door/window frames can later use this same occupancy key.
    constexpr bool TryWallKey(FCell Cell, ESide Side, FWallKey& Out) noexcept
    {
        if (!IsValid(Cell)) return false;
        FWallKey Candidate{Cell, EAxis::AlongX};
        switch (Side)
        {
        case ESide::North: break;
        case ESide::East: Candidate.Axis = EAxis::AlongY; break;
        case ESide::South: --Candidate.Cell.Y; break;
        case ESide::West: --Candidate.Cell.X; Candidate.Axis = EAxis::AlongY; break;
        default: return false;
        }
        // Permit boundary walls even if the outside neighbor falls outside the cell domain.
        Out = Candidate;
        return true;
    }

    template<class HasFoundation>
    constexpr bool IsWallSupported(FCell Cell, ESide Side, HasFoundation&& Has) 
    {
        FWallKey Key;
        if (!TryWallKey(Cell, Side, Key)) return false;
        if (Has(Cell)) return true;
        FCell Neighbor;
        return TryAdjacent(Cell, Side, Neighbor) && Has(Neighbor);
    }
}
