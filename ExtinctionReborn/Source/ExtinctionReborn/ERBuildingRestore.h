#pragma once

#include "ERBuildingStaging.h"
#include <limits>

namespace ERBuildingLayout
{
    constexpr std::size_t MaxIsolatedSavePieces=512;

    // Reconstruct from canonical records in support order. Source == target
    // because restore is a test-world reconstruction, not a player action.
    inline bool TryMakeRestoreRequests(const FOccupancySnapshot& Snapshot,std::vector<FBuildRequest>& Out)
    {
        if(Snapshot.Foundations.size()>MaxIsolatedSavePieces ||
           Snapshot.Edges.size()>MaxIsolatedSavePieces ||
           Snapshot.Roofs.size()>MaxIsolatedSavePieces ||
           Snapshot.Foundations.size()+Snapshot.Edges.size()+Snapshot.Roofs.size()>MaxIsolatedSavePieces)
            return false;
        FOccupancy Validated;
        if(Validated.Restore(Snapshot)!=ERestoreResult::Success) return false;
        const auto C=Validated.Capture();
        std::vector<FBuildRequest> Requests;
        auto Append=[&](EBuildPart Part,FPoint3 Target)
        { Requests.push_back({Part,EBuildAction::Place,Target,Target}); };
        for(auto Cell:C.Foundations)
            Append(EBuildPart::Foundation,{Cell.X*CellSizeCm,Cell.Y*CellSizeCm,0});
        for(const auto& Edge:C.Edges)
        {
            const bool AlongX=Edge.Key.Axis==EAxis::AlongX;
            const auto Part=Edge.Part==EEdgePart::DoorFrame?EBuildPart::DoorFrame:
                Edge.Part==EEdgePart::WindowFrame?EBuildPart::WindowFrame:EBuildPart::Wall;
            Append(Part,{(Edge.Key.Cell.X+(AlongX?0.0:0.5))*CellSizeCm,
                (Edge.Key.Cell.Y+(AlongX?0.5:0.0))*CellSizeCm,WallHeightCm/2});
        }
        for(auto Cell:C.Roofs)
            Append(EBuildPart::Roof,{Cell.X*CellSizeCm,Cell.Y*CellSizeCm,WallHeightCm});
        Out.swap(Requests);
        return true;
    }

    // Isolated restore validates every new piece against fresh world evidence.
    // No payment/refund or actual inventory save is part of this test contract.
    template<class TEvidence>
    bool PrepareIsolatedRestore(const FOccupancySnapshot& Snapshot,TEvidence&& EvidenceFor,FOccupancy& Out)
    {
        std::vector<FBuildRequest> Requests;
        if(!TryMakeRestoreRequests(Snapshot,Requests)) return false;
        FOccupancy Candidate;
        for(const auto& Request:Requests)
        {
            FOccupancy Next;
            if(PreparePaidBuild(Candidate,Request,std::numeric_limits<int>::max(),EvidenceFor(Request),Next)
                .Status!=ETransactionStatus::Success) return false;
            Candidate=std::move(Next);
        }
        Out=std::move(Candidate);
        return true;
    }
}
