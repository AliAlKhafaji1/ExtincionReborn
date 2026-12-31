#pragma once

#include "ERBuildingTransaction.h"

namespace ERBuildingLayout
{
    // Stage creates hidden, non-interactive geometry for the full candidate.
    // Discard must safely clean even a partially staged candidate. Debit is atomic.
    // Publish must be a non-failing, synchronous switch of already staged geometry;
    // it must not allocate/spawn or call user/gameplay callbacks. Adapters own this
    // contract; only the pure ordering is verified by standalone tests.
    template<class TStage,class TDiscard,class TDebit,class TPublish>
    FBuildOutcome CommitStagedBuild(FOccupancy& Layout,const FBuildRequest& Request,
        int AvailableWood,const FBuildEvidence& Evidence,TStage&& Stage,
        TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish)
    {
        FOccupancy Candidate;
        auto Result=PreparePaidBuild(Layout,Request,AvailableWood,Evidence,Candidate);
        if(Result.Status!=ETransactionStatus::Success) return Result;
        const auto Snapshot=Candidate.Capture();
        if(!Stage(Snapshot))
        {
            Discard();
            Result.Status=ETransactionStatus::WorldStageRejected;
            return Result;
        }
        if(Result.RequiredWood>0 && !Debit(Result.RequiredWood))
        {
            Discard();
            Result.Status=ETransactionStatus::PaymentRejected;
            return Result;
        }
        Layout=std::move(Candidate);
        Publish();
        return Result;
    }
}
