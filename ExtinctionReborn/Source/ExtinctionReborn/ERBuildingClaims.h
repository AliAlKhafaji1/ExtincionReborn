#pragma once
#include "ERBuildingFurnishings.h"
#include "ERBuildingRestore.h"

namespace ERBuildingLayout
{
    // Test identities only; not a network authentication/permission system.
    using FClaimMap=std::map<FCell,int,FCellLess>;
    struct FClaims {bool Enabled=false;FClaimMap Owners;};
    inline bool ValidTestOwner(int Owner){return Owner==1 || Owner==2;}
    inline bool ValidateClaims(const FOccupancySnapshot& S,const FClaims& Claims)
    {
        if((!Claims.Enabled && !Claims.Owners.empty()) || Claims.Owners.size()>MaxIsolatedSavePieces) return false;
        FOccupancy L;
        if(L.Restore(S)!=ERestoreResult::Success) return false;
        for(const auto& P:Claims.Owners)
            if(!ValidTestOwner(P.second) || !L.HasFoundation(P.first)) return false;
        return true;
    }
    inline int ClaimOwner(const FClaims& Claims,FCell Cell)
    {
        auto I=Claims.Owners.find(Cell);
        return I==Claims.Owners.end()?0:I->second;
    }
    inline bool CanEditClaimCell(const FClaims& Claims,FCell Cell,int Owner)
    {return !Claims.Enabled || (ValidTestOwner(Owner) && (ClaimOwner(Claims,Cell)==0 || ClaimOwner(Claims,Cell)==Owner));}
    inline bool CanEditClaimBuild(const FClaims& Claims,const FBuildRequest& R,int Owner)
    {
        if(!Claims.Enabled) return true;
        FResolvedPlacement P;
        if(ResolvePlacement(R,P)!=EBuildStatus::Success || !CanEditClaimCell(Claims,P.Cell,Owner)) return false;
        FCell N;
        if(IsEdgePart(R.Part) && TryAdjacent(P.Cell,P.Side,N)) return CanEditClaimCell(Claims,N,Owner);
        // Keep new foundations from joining a foreign claimed foundation directly.
        if(R.Part==EBuildPart::Foundation && R.Action==EBuildAction::Place)
            for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
                if(TryAdjacent(P.Cell,Side,N) && !CanEditClaimCell(Claims,N,Owner)) return false;
        return true;
    }
    inline bool CanEditClaimFurniture(const FClaims& Claims,const FFurnishRequest& R,int Owner)
    {
        if(!Claims.Enabled) return true;
        FCell C,N;
        if(!TryResolveFurniture(R,C) || !CanEditClaimCell(Claims,C,Owner)) return false;
        if(IsBridge(R.Kind))
        {
            const auto Side=R.Kind==EFurniture::BridgeNorthSouth?ESide::North:ESide::East;
            for(auto Direction:{Side,OppositeSide(Side)})
                if(!TryAdjacent(C,Direction,N) || !CanEditClaimCell(Claims,N,Owner)) return false;
        }
        if(IsDock(R.Kind) && (!TryAdjacent(C,DockBankSide(R.Kind),N) || !CanEditClaimCell(Claims,N,Owner))) return false;
        if(IsStair(R.Kind) && (!TryAdjacent(C,StairSide(R.Kind),N) || !CanEditClaimCell(Claims,N,Owner))) return false;
        return true;
    }
    inline FClaims RetainClaims(const FOccupancySnapshot& S,const FClaims& Claims)
    {
        FClaims Result;Result.Enabled=Claims.Enabled;
        for(const auto& C:S.Foundations)
        {
            auto I=Claims.Owners.find(C);
            if(I!=Claims.Owners.end()) Result.Owners.insert(*I);
        }
        return Result;
    }
    // Claim/release connected foundation group atomically; cannot absorb
    // any foreign claimed tile. New expansion stays unclaimed until claimed.
    inline bool PrepareSettlementClaim(const FOccupancySnapshot& S,const FFurnishings& Furniture,
        const FClaims& Claims,FCell Start,int Owner,bool Release,FClaims& Out)
    {
        if(!Claims.Enabled || !ValidTestOwner(Owner) || !ValidateClaims(S,Claims) || !ValidateFurnishings(S,Furniture)) return false;
        FOccupancy L;
        if(L.Restore(S)!=ERestoreResult::Success || !L.HasFoundation(Start)) return false;
        std::vector<FCell> Queue{Start};std::set<FCell,FCellLess> Seen{Start};
        auto Candidate=Claims;
        bool Changed=false;
        for(std::size_t I=0;I<Queue.size();++I)
        {
            const FCell C=Queue[I];
            const int Existing=ClaimOwner(Claims,C);
            if(Existing!=0 && Existing!=Owner) return false;
            if(Release) {if(Candidate.Owners.erase(C)) Changed=true;}
            else if(!Existing) {Candidate.Owners.emplace(C,Owner);Changed=true;}
            for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
            {
                FCell N;
                if(TryConnectedFoundation(L,Furniture,C,Side,N) && Seen.insert(N).second) Queue.push_back(N);
            }
        }
        if(!Changed || !ValidateClaims(S,Candidate)) return false;
        Out=std::move(Candidate);return true;
    }
}
