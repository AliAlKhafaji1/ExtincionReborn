#pragma once
#include "ERBuildingFurnishings.h"
#include "ERBuildingRestore.h"
#include "ERBuildingDoors.h"

namespace ERBuildingLayout
{
    constexpr double UpperStoreyZ=WallHeightCm+RoofDepthCm;
    struct FUpperStorey
    {
        std::vector<FEdgeRecord> Edges;
        std::vector<FCell> Roofs;
        FClosedDoors ClosedDoors;
        std::size_t Count() const {return Edges.size()+Roofs.size();}
    };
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
        if(!TryDoorGeometry(Candidate.Capture(),Upper.ClosedDoors,Panels)) return false;
        // A stair must have an unobstructed exit at its roof landing.
        for(const auto& P:Furniture)
            if(IsStair(P.second.Kind))
            {
                FCell Landing; EEdgePart Part;
                const auto Side=StairSide(P.second.Kind);
                if(!TryAdjacent(P.first,Side,Landing) || Candidate.TryGetEdge(Landing,OppositeSide(Side),Part)) return false;
            }
        Out=std::move(Candidate);return true;
    }
    inline bool TryUpperGeometry(const FOccupancySnapshot& Base,const FFurnishings& Furniture,
        const FUpperStorey& Upper,std::vector<FBox>& Out)
    {
        FOccupancy L;
        if(!TryMakeUpperLayout(Base,Furniture,Upper,L)) return false;
        std::vector<FBox> Result;
        const auto S=L.Capture();
        for(const auto& E:S.Edges) AppendEdgeGeometry(E,Result);
        for(const auto C:S.Roofs)
            Result.push_back({C.X*CellSizeCm,C.Y*CellSizeCm,WallHeightCm+RoofDepthCm/2,
                CellSizeCm,CellSizeCm,RoofDepthCm});
        std::vector<FBox> Panels;
        if(!TryDoorGeometry(S,Upper.ClosedDoors,Panels)) return false;
        Result.insert(Result.end(),Panels.begin(),Panels.end());
        for(auto& B:Result) B.Z+=UpperStoreyZ;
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
        FUpperStorey Candidate{S.Edges,S.Roofs,RetainExistingDoors(S,Upper.ClosedDoors)};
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
