#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingStaging.h"
#include <cassert>
#include <iostream>
#include <string>

using namespace ERBuildingLayout;
using S=ETransactionStatus;
using P=EBuildPart;
using A=EBuildAction;

int main()
{
    FOccupancy Layout;
    FBuildRequest Request{P::Foundation,A::Place,{0,0,160},{0,0,0}};
    FBuildEvidence E;
    E.HasAnchor=true; E.Part=P::Foundation; E.Clearance=EClearance::Clear;
    E.Ground.fill({true,-FoundationDepthCm});
    int Wood=8;
    bool Staged=false,AllowStage=true,AllowDebit=true;
    std::size_t VisiblePieces=0,StagedPieces=0;
    std::string Calls;
    auto Stage=[&](const FOccupancySnapshot& Snapshot)
    {
        Calls+='S'; Staged=true; StagedPieces=Snapshot.Foundations.size();
        assert(Layout.FoundationCount()==VisiblePieces);
        return AllowStage;
    };
    auto Discard=[&](){Calls+='X'; assert(Staged); Staged=false; StagedPieces=0;};
    auto Debit=[&](int Amount)
    {
        Calls+='D'; assert(Staged && Layout.FoundationCount()==VisiblePieces);
        if(!AllowDebit) return false;
        Wood-=Amount; return true;
    };
    auto Publish=[&]()
    {
        Calls+='P'; assert(Staged && Layout.FoundationCount()==StagedPieces);
        VisiblePieces=StagedPieces; Staged=false;
    };
    auto Build=[&](){return CommitStagedBuild(Layout,Request,Wood,E,Stage,Discard,Debit,Publish);};

    E.Clearance=EClearance::Blocked;
    assert(Build().Status==S::Obstructed && Calls.empty() && Wood==8);
    E.Clearance=EClearance::Clear;
    AllowStage=false;
    assert(Build().Status==S::WorldStageRejected && Calls=="SX");
    assert(Wood==8 && Layout.FoundationCount()==0 && VisiblePieces==0 && !Staged);
    Calls.clear(); AllowStage=true; AllowDebit=false;
    assert(Build().Status==S::PaymentRejected && Calls=="SDX");
    assert(Wood==8 && Layout.FoundationCount()==0 && VisiblePieces==0 && !Staged);
    Calls.clear(); AllowDebit=true;
    assert(Build().Status==S::Success && Calls=="SDP");
    assert(Wood==0 && VisiblePieces==1 && Layout.FoundationCount()==1 && !Staged);
    Calls.clear();
    assert(Build().Status==S::PlacementRejected && Calls.empty());

    Request.Action=A::Remove;
    AllowStage=false;
    assert(Build().Status==S::WorldStageRejected && Calls=="SX");
    assert(Wood==0 && VisiblePieces==1 && Layout.FoundationCount()==1);
    Calls.clear(); AllowStage=true;
    assert(Build().Status==S::Success && Calls=="SP");
    assert(Wood==0 && VisiblePieces==0 && Layout.FoundationCount()==0 && !Staged);
    std::cout << "PASS: rejection before staging, partial stage cleanup, failed payment rollback, publish after debit, duplicate rejection and zero-refund removal\n";
}
