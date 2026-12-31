#pragma once
#include "ERBuildingPlacement.h"
#include <utility>

namespace ERBuildingLayout
{
    enum class EBuildTier : std::uint8_t { Wood, Stone, Metal };
    struct FPieceKey
    {
        EBuildPart Part;
        FCell Cell;
        EAxis Axis=EAxis::AlongX;
    };
    struct FPieceKeyLess
    {
        bool operator()(const FPieceKey& A,const FPieceKey& B) const
        {
            if(A.Part!=B.Part) return A.Part<B.Part;
            return FWallKeyLess{}({A.Cell,A.Axis},{B.Cell,B.Axis});
        }
    };
    using FUpgradeState=std::map<FPieceKey,EBuildTier,FPieceKeyLess>;

    inline bool TryResolvePieceKey(const FBuildRequest& Request,FPieceKey& Out)
    {
        FResolvedPlacement P;
        if(ResolvePlacement(Request,P)!=EBuildStatus::Success) return false;
        FPieceKey Result{Request.Part,P.Cell};
        if(IsEdgePart(Request.Part))
        {
            FWallKey Key;
            if(!TryWallKey(P.Cell,P.Side,Key)) return false;
            Result.Cell=Key.Cell;Result.Axis=Key.Axis;
        }
        Out=Result;
        return true;
    }

    inline bool PieceExists(const FOccupancySnapshot& S,const FPieceKey& Key)
    {
        if(Key.Part==EBuildPart::Foundation || Key.Part==EBuildPart::Roof)
        {
            if(Key.Axis!=EAxis::AlongX) return false;
            const auto& Cells=Key.Part==EBuildPart::Foundation?S.Foundations:S.Roofs;
            for(const auto C:Cells) if(C==Key.Cell) return true;
        }
        else if(IsEdgePart(Key.Part))
        {
            for(const auto& E:S.Edges)
                if(E.Key==FWallKey{Key.Cell,Key.Axis} && E.Part==EdgePart(Key.Part)) return true;
        }
        return false;
    }

    inline bool ValidateUpgrades(const FOccupancySnapshot& Snapshot,const FUpgradeState& State)
    {
        FOccupancy Layout;
        if(Layout.Restore(Snapshot)!=ERestoreResult::Success) return false;
        for(const auto& Pair:State)
            if(!PieceExists(Snapshot,Pair.first) || (Pair.second!=EBuildTier::Stone && Pair.second!=EBuildTier::Metal)) return false;
        return true;
    }

    inline FUpgradeState RetainUpgrades(const FOccupancySnapshot& S,const FUpgradeState& State)
    {
        FUpgradeState Out;
        for(const auto& Entry:State)
            if(PieceExists(S,Entry.first)) Out.insert(Entry);
        return Out;
    }

    // Provisional game economy; Stone and Metal are abstract resource kinds.
    // The UE item/material adapter is deliberately separate from this logic.
    enum class EUpgradeStatus : std::uint8_t { Success, Invalid, Missing, MaxTier, InsufficientResource, PaymentRejected, WorldStageRejected };
    struct FUpgradeOutcome
    {
        EUpgradeStatus Status=EUpgradeStatus::Invalid;
        EBuildTier Resource=EBuildTier::Wood;
        int Cost=0;
    };
    constexpr int UpgradeCost(EBuildPart Part,EBuildTier To)
    {
        const int Base=Part==EBuildPart::Foundation?8:Part==EBuildPart::Wall?5:Part==EBuildPart::Fence?4:
            (Part==EBuildPart::Roof || Part==EBuildPart::DoorFrame || Part==EBuildPart::WindowFrame || Part==EBuildPart::GateFrame)?6:0;
        return To==EBuildTier::Stone?Base*2:To==EBuildTier::Metal?Base*3:0;
    }

    inline FUpgradeOutcome PrepareUpgradePiece(const FOccupancySnapshot& Snapshot,const FUpgradeState& State,
        const FBuildRequest& Request,int AvailableStone,int AvailableMetal,FUpgradeState& Out)
    {
        FPieceKey Key;
        if(Request.Action!=EBuildAction::Place || !TryResolvePieceKey(Request,Key) ||
            !ValidateUpgrades(Snapshot,State)) return {};
        if(!PieceExists(Snapshot,Key)) return {EUpgradeStatus::Missing};
        const auto It=State.find(Key);
        const auto Tier=It==State.end()?EBuildTier::Wood:It->second;
        if(Tier==EBuildTier::Metal) return {EUpgradeStatus::MaxTier};
        const auto Next=Tier==EBuildTier::Wood?EBuildTier::Stone:EBuildTier::Metal;
        const int Cost=UpgradeCost(Key.Part,Next);
        if((Next==EBuildTier::Stone?AvailableStone:AvailableMetal)<Cost)
            return {EUpgradeStatus::InsufficientResource,Next,Cost};
        auto Candidate=State;
        Candidate[Key]=Next;
        Out.swap(Candidate);
        return {EUpgradeStatus::Success,Next,Cost};
    }

    // Stage before payment. Stage/discard/publish are the same contracts used by
    // building placement. Prepare and staging never spend resources.
    template<class TStage,class TDiscard,class TDebit,class TPublish>
    FUpgradeOutcome CommitStagedUpgrade(const FOccupancySnapshot& Snapshot,FUpgradeState& State,
        const FBuildRequest& Request,int AvailableStone,int AvailableMetal,TStage&& Stage,
        TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish)
    {
        FUpgradeState Candidate;
        auto Result=PrepareUpgradePiece(Snapshot,State,Request,AvailableStone,AvailableMetal,Candidate);
        if(Result.Status!=EUpgradeStatus::Success) return Result;
        if(!Stage(Candidate))
        {
            Discard();
            Result.Status=EUpgradeStatus::WorldStageRejected;
            return Result;
        }
        if(!Debit(Result.Resource,Result.Cost))
        {
            Discard();
            Result.Status=EUpgradeStatus::PaymentRejected;
            return Result;
        }
        State.swap(Candidate);
        Publish();
        return Result;
    }

    template<class TDebit>
    FUpgradeOutcome TryUpgradePiece(const FOccupancySnapshot& Snapshot,FUpgradeState& State,
        const FBuildRequest& Request,int AvailableStone,int AvailableMetal,TDebit&& Debit)
    {
        return CommitStagedUpgrade(Snapshot,State,Request,AvailableStone,AvailableMetal,
            [](const FUpgradeState&){return true;},[](){},std::forward<TDebit>(Debit),[](){});
    }
}
