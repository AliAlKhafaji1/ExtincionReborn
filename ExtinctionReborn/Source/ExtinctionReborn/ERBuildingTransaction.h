#pragma once

#include "ERBuildingPlacement.h"
#include <array>
#include <type_traits>
#include <utility>

namespace ERBuildingLayout
{
    // Provisional game balance only, matching the prior 8-Wood foundation prototype.
    constexpr int WoodCost(EBuildPart Part)
    {
        switch (Part)
        {
        case EBuildPart::Foundation: return 8;
        case EBuildPart::Wall: return 5;
        case EBuildPart::Fence: return 4;
        case EBuildPart::GateFrame: return 6;
        case EBuildPart::DoorFrame:
        case EBuildPart::WindowFrame:
        case EBuildPart::Roof: return 6;
        }
        return 0;
    }

    enum class EClearance : std::uint8_t { Unknown, Clear, Blocked };
    struct FGroundSample { bool Hit=false; double HeightCm=0; };
    struct FBuildEvidence
    {
        bool HasAnchor=false;
        EBuildPart Part=EBuildPart::Foundation;
        FPoint3 Anchor;
        EClearance Clearance=EClearance::Unknown;
        std::array<FGroundSample,9> Ground{};
    };
    constexpr double MaxGroundVariationCm=20.0;
    constexpr double GroundToleranceCm=15.0;
    constexpr double GroundFootprintInsetCm=10.0;

    // Nine points from center to corners/edge midpoints. Expected terrain is
    // foundation bottom (Z=-30), since this prototype has one fixed elevation.
    inline std::array<FPoint3,9> FoundationGroundPoints(const FResolvedPlacement& P)
    {
        std::array<FPoint3,9> Points{};
        constexpr double Offset=CellSizeCm/2-GroundFootprintInsetCm;
        std::size_t Index=0;
        for(int X=-1;X<=1;++X)
            for(int Y=-1;Y<=1;++Y)
                Points[Index++]={P.Anchor.X+X*Offset,P.Anchor.Y+Y*Offset,-FoundationDepthCm};
        return Points;
    }
    enum class ETransactionStatus : std::uint8_t
    {
        Success, PlacementRejected, MissingEvidence, Obstructed, InvalidGround, InsufficientWood, PaymentRejected, WorldStageRejected
    };
    struct FBuildOutcome
    {
        ETransactionStatus Status=ETransactionStatus::PlacementRejected;
        EBuildStatus Placement=EBuildStatus::Invalid;
        int RequiredWood=0;
    };

    inline FBuildOutcome PreparePaidBuild(const FOccupancy& Layout,const FBuildRequest& Request,
        int AvailableWood,const FBuildEvidence& Evidence,FOccupancy& CandidateOut)
    {
        FResolvedPlacement Resolved;
        const auto ResolvedStatus=ResolvePlacement(Request,Resolved);
        if(ResolvedStatus!=EBuildStatus::Success)
            return {ETransactionStatus::PlacementRejected,ResolvedStatus,0};
        const bool Add=Request.Action==EBuildAction::Place;
        const int Cost=Add?WoodCost(Request.Part):0;
        FOccupancy Candidate=Layout;
        const auto Placement=ApplyPlacement(Candidate,Request);
        if(Placement!=EBuildStatus::Success)
            return {ETransactionStatus::PlacementRejected,Placement,Cost};

        if(Add)
        {
            if(!Evidence.HasAnchor || Evidence.Part!=Request.Part ||
                !Finite(Evidence.Anchor) || !Within(Evidence.Anchor,Resolved.Anchor,0.0) ||
                (Evidence.Clearance!=EClearance::Clear && Evidence.Clearance!=EClearance::Blocked))
                return {ETransactionStatus::MissingEvidence,Placement,Cost};
            if(Evidence.Clearance==EClearance::Blocked)
                return {ETransactionStatus::Obstructed,Placement,Cost};
            if(Request.Part==EBuildPart::Foundation)
            {
                double Low=0,High=0;
                for(std::size_t I=0;I<Evidence.Ground.size();++I)
                {
                    const auto& Sample=Evidence.Ground[I];
                    if(!Sample.Hit || !std::isfinite(Sample.HeightCm) ||
                        std::abs(Sample.HeightCm+FoundationDepthCm)>GroundToleranceCm)
                        return {ETransactionStatus::InvalidGround,Placement,Cost};
                    if(I==0 || Sample.HeightCm<Low) Low=Sample.HeightCm;
                    if(I==0 || Sample.HeightCm>High) High=Sample.HeightCm;
                }
                if(High-Low>MaxGroundVariationCm)
                    return {ETransactionStatus::InvalidGround,Placement,Cost};
            }
            if(AvailableWood<Cost) return {ETransactionStatus::InsufficientWood,Placement,Cost};
        }
        // Move only after every check. No allocation can fail after payment in CommitPaidBuild.
        static_assert(std::is_nothrow_move_assignable<FOccupancy>::value,"Occupancy must support no-throw commit");
        CandidateOut=std::move(Candidate);
        return {ETransactionStatus::Success,Placement,Cost};
    }

    // Only the adapter may generate evidence from the current world; the pure
    // rules do not perform traces. Preview never spends inventory.
    inline FBuildOutcome PreviewPaidBuild(const FOccupancy& Layout,const FBuildRequest& Request,
        int AvailableWood,const FBuildEvidence& Evidence,FOccupancySnapshot& Out)
    {
        FOccupancy Candidate;
        const auto Result=PreparePaidBuild(Layout,Request,AvailableWood,Evidence,Candidate);
        if(Result.Status==ETransactionStatus::Success) Out=Candidate.Capture();
        return Result;
    }

    // ConsumeWood must debit the requested amount all-or-nothing or return false.
    // No refund on removal in this prototype, so deletion cannot generate wood.
    // This transaction commits LOGICAL occupancy only, not spawned Unreal actors.
    template<class TConsume>
    FBuildOutcome CommitPaidBuild(FOccupancy& Layout,const FBuildRequest& Request,
        int AvailableWood,const FBuildEvidence& FreshEvidence,TConsume&& ConsumeWood)
    {
        FOccupancy Candidate;
        auto Result=PreparePaidBuild(Layout,Request,AvailableWood,FreshEvidence,Candidate);
        if(Result.Status!=ETransactionStatus::Success) return Result;
        if(Result.RequiredWood>0 && !ConsumeWood(Result.RequiredWood))
        {
            Result.Status=ETransactionStatus::PaymentRejected;
            return Result;
        }
        Layout=std::move(Candidate);
        return Result;
    }
}
