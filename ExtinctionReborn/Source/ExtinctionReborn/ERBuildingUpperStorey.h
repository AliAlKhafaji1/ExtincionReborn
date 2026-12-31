#pragma once
#include "ERBuildingFurnishings.h"
#include "ERBuildingRestore.h"
#include "ERBuildingTierGeometry.h"

namespace ERBuildingLayout
{
    constexpr double UpperStoreyZ=WallHeightCm+RoofDepthCm;
    struct FUpperStorey
    {
        std::vector<FEdgeRecord> Edges;
        std::vector<FCell> Roofs;
        FClosedDoors ClosedDoors;
        FUpgradeState Upgrades;
        FFurnishings Furniture;
        std::size_t Count() const {return Edges.size()+Roofs.size()+Furniture.size();}
    };
    inline bool IsUpperFurniture(EFurniture Kind)
    {return Kind==EFurniture::Chest || Kind==EFurniture::Table || Kind==EFurniture::Bed;}
    inline bool TryMakeUpperLayout(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        const FUpperStorey& Upper,FOccupancy& Out)
    {
        if(!ValidateFurnishings(Base,Furniture)) return false;
        FOccupancySnapshot Virtual;
        Virtual.Foundations=Base.Roofs; // base roof surfaces are the upper floor
        Virtual.Edges=Upper.Edges;Virtual.Roofs=Upper.Roofs;
        for(const auto& E:Upper.Edges) if(!IsRoofSupport(E.Part)) return false;
        FOccupancy Candidate;
        if(Candidate.Restore(Virtual)!=ERestoreResult::Success) return false;
        std::vector<FBox> Panels;
        if(!TryDoorGeometry(Candidate.Capture(),Upper.ClosedDoors,Panels) ||
            !ValidateUpgrades(Candidate.Capture(),Upper.Upgrades)) return false;
        if(!ValidateFurnishings(Candidate.Capture(),Upper.Furniture)) return false;
        for(const auto& P:Upper.Furniture) if(!IsUpperFurniture(P.second.Kind)) return false;
        for(const auto& P:Upper.Upgrades)
            if(P.first.Part==EBuildPart::Foundation) return false; // virtual floor is a ground roof
        // A stair must have an unobstructed exit at its roof landing.
        for(const auto& P:Furniture)
            if(IsStair(P.second.Kind))
            {
                FCell Landing; EEdgePart Part;
                const auto Side=StairSide(P.second.Kind);
                if(!TryAdjacent(P.first,Side,Landing) || Candidate.TryGetEdge(Landing,OppositeSide(Side),Part) || Upper.Furniture.count(Landing)) return false;
            }
        Out=std::move(Candidate);return true;
    }
    inline bool TryUpperTierGeometry(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        const FUpperStorey& Upper,std::vector<FTierBox>& Out)
    {
        FOccupancy L;
        if(!TryMakeUpperLayout(Base,Furniture,Upper,L)) return false;
        const auto S=L.Capture();
        std::vector<FTierBox> Result;
        if(!TryBuildTierGeometry(S,Upper.ClosedDoors,Upper.Upgrades,Result)) return false;
        // The helper emits one box per foundation first. Virtual foundations
        // are already present as ground roofs, so never render them twice.
        Result.erase(Result.begin(),Result.begin()+S.Foundations.size());
        for(const auto& P:Upper.Furniture)
        {
            std::vector<FBox> Parts;
            if(!TryFurnitureGeometry(P.first,P.second.Kind,Parts)) return false;
            for(const auto& B:Parts) Result.push_back({B,EBuildTier::Wood});
        }
        for(auto& B:Result) B.Box.Z+=UpperStoreyZ;
        Out.swap(Result);return true;
    }
    inline bool TryUpperGeometry(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        const FUpperStorey& Upper,std::vector<FBox>& Out)
    {
        std::vector<FTierBox> TierBoxes;
        if(!TryUpperTierGeometry(Base,Furniture,Upper,TierBoxes)) return false;
        std::vector<FBox> Result;
        for(const auto& B:TierBoxes) Result.push_back(B.Box);
        Out.swap(Result);return true;
    }
    inline FBuildOutcome PrepareUpperBuild(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        const FUpperStorey& Upper,const FBuildRequest& Request,int Wood,const FBuildEvidence& Evidence,FUpperStorey& Out)
    {
        if(Request.Part!=EBuildPart::Wall && Request.Part!=EBuildPart::DoorFrame &&
            Request.Part!=EBuildPart::WindowFrame && Request.Part!=EBuildPart::Roof) return {};
        FOccupancy L,Next;
        if(!TryMakeUpperLayout(Base,Furniture,Upper,L)) return {};
        auto Result=PreparePaidBuild(L,Request,Wood,Evidence,Next);
        if(Result.Status!=ETransactionStatus::Success) return Result;
        const auto S=Next.Capture();
        FUpperStorey Candidate{S.Edges,S.Roofs,RetainExistingDoors(S,Upper.ClosedDoors),RetainUpgrades(S,Upper.Upgrades),Upper.Furniture};
        FOccupancy Check;
        if(!TryMakeUpperLayout(Base,Furniture,Candidate,Check) ||
            Base.Foundations.size()+Base.Edges.size()+Base.Roofs.size()+Furniture.size()+Candidate.Count()>MaxIsolatedSavePieces)
            return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,Result.RequiredWood};
        Out=std::move(Candidate);return Result;
    }
    // Clearance callback receives panel geometry relative to the upper grid.
    // Ground and upper door states use independent key sets.
    template<class TClear>
    bool PrepareUpperDoorToggle(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        const FUpperStorey& Upper,const FBuildRequest& Request,TClear&& Clear,FUpperStorey& Out)
    {
        if(Request.Part!=EBuildPart::DoorFrame) return false;
        FOccupancy Virtual;
        if(!TryMakeUpperLayout(Base,Furniture,Upper,Virtual)) return false;
        FUpperStorey Candidate=Upper;
        if(!PrepareDoorToggle(Virtual.Capture(),Upper.ClosedDoors,Request,Clear,Candidate.ClosedDoors)) return false;
        Out=std::move(Candidate);
        return true;
    }
    template<class TClear>
    FFurnishOutcome PrepareUpperFurnish(const FOccupancySnapshot& Base,const FFurnishings& Ground,
        const FUpperStorey& Upper,const FFurnishRequest& R,int Wood,TClear&& Clear,FUpperStorey& Out)
    {
        if(!IsUpperFurniture(R.Kind)) return {};
        FOccupancy Virtual;
        if(!TryMakeUpperLayout(Base,Ground,Upper,Virtual)) return {};
        FUpperStorey Candidate=Upper;
        auto Result=PrepareFurnish(Virtual.Capture(),Upper.Furniture,R,Wood,Clear,Candidate.Furniture);
        if(Result.Status!=EFurnishStatus::Success) return Result;
        FOccupancy Check;
        if(Base.Foundations.size()+Base.Edges.size()+Base.Roofs.size()+Ground.size()+Candidate.Count()>MaxIsolatedSavePieces ||
            !TryMakeUpperLayout(Base,Ground,Candidate,Check)) return {EFurnishStatus::StageRejected,Result.Cost};
        Out=std::move(Candidate);return Result;
    }
    template<class TClear,class TStage,class TDiscard,class TDebit,class TPublish>
    FFurnishOutcome CommitUpperFurnish(const FOccupancySnapshot& Base,const FFurnishings& Ground,
        FUpperStorey& Upper,const FFurnishRequest& R,int Wood,TClear&& Clear,TStage&& Stage,
        TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish)
    {
        FUpperStorey Candidate;
        auto Result=PrepareUpperFurnish(Base,Ground,Upper,R,Wood,Clear,Candidate);
        if(Result.Status!=EFurnishStatus::Success) return Result;
        if(!Stage(Candidate)){Discard();return {EFurnishStatus::StageRejected,Result.Cost};}
        if(Result.Cost && !Debit(Result.Cost)){Discard();return {EFurnishStatus::PaymentRejected,Result.Cost};}
        Upper=std::move(Candidate);Publish();return Result;
    }
    template<class TStage,class TDiscard,class TDebit,class TPublish>
    FUpgradeOutcome CommitUpperUpgrade(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        FUpperStorey& Upper,const FBuildRequest& Request,int Stone,int Metal,TStage&& Stage,
        TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish)
    {
        if(Request.Part!=EBuildPart::Wall && Request.Part!=EBuildPart::DoorFrame &&
            Request.Part!=EBuildPart::WindowFrame && Request.Part!=EBuildPart::Roof) return {};
        FOccupancy Virtual;
        if(!TryMakeUpperLayout(Base,Furniture,Upper,Virtual)) return {};
        return CommitStagedUpgrade(Virtual.Capture(),Upper.Upgrades,Request,Stone,Metal,
            [&](const FUpgradeState& Tiers)
            {
                auto Candidate=Upper;
                Candidate.Upgrades=Tiers;
                return Stage(Candidate);
            },Discard,Debit,Publish);
    }
    template<class TStage,class TDiscard,class TDebit,class TPublish>
    FBuildOutcome CommitUpperBuild(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        FUpperStorey& Upper,const FBuildRequest& Request,int Wood,const FBuildEvidence& Evidence,
        TStage&& Stage,TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish)
    {
        FUpperStorey Candidate;
        auto Result=PrepareUpperBuild(Base,Furniture,Upper,Request,Wood,Evidence,Candidate);
        if(Result.Status!=ETransactionStatus::Success) return Result;
        if(!Stage(Candidate)){Discard();Result.Status=ETransactionStatus::WorldStageRejected;return Result;}
        if(Result.RequiredWood && !Debit(Result.RequiredWood))
        {Discard();Result.Status=ETransactionStatus::PaymentRejected;return Result;}
        Upper=std::move(Candidate);Publish();return Result;
    }
}
