#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingTransaction.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ERBuildingLayout;
using S=ETransactionStatus;
using P=EBuildPart;
using A=EBuildAction;

static FBuildEvidence EvidenceFor(FBuildRequest Request)
{
    FResolvedPlacement R;
    assert(ResolvePlacement(Request,R)==EBuildStatus::Success);
    FBuildEvidence E;
    E.HasAnchor=true; E.Part=Request.Part; E.Anchor=R.Anchor; E.Clearance=EClearance::Clear;
    E.Ground.fill({true,-FoundationDepthCm});
    return E;
}

int main()
{
    FOccupancy O;
    int Wood=8, Charges=0;
    auto Debit=[&](int Amount){ ++Charges; if(Wood<Amount)return false; Wood-=Amount; return true; };
    FBuildRequest F{P::Foundation,A::Place,{0,0,160},{0,0,0}};
    auto E=EvidenceFor(F);
    FOccupancySnapshot Preview;
    FResolvedPlacement Resolved; assert(ResolvePlacement(F,Resolved)==EBuildStatus::Success);
    const auto Points=FoundationGroundPoints(Resolved);
    assert(Points.size()==9 && Points.front().X==-140 && Points.back().Y==140 && Points[4].Z==-30);

    assert(PreviewPaidBuild(O,F,Wood,E,Preview).Status==S::Success);
    assert(Preview.Foundations.size()==1 && O.FoundationCount()==0 && Wood==8 && Charges==0);
    auto Reject=[&](FBuildEvidence Bad,S Expected,int Available=8)
    {
        assert(CommitPaidBuild(O,F,Available,Bad,Debit).Status==Expected);
        assert(O.FoundationCount()==0 && Wood==8 && Charges==0);
    };
    Reject({},S::MissingEvidence);
    auto Bad=E; Bad.Anchor.X=300; Reject(Bad,S::MissingEvidence);
    Bad=E; Bad.Part=P::Wall; Reject(Bad,S::MissingEvidence);
    Bad=E; Bad.Clearance=EClearance::Blocked; Reject(Bad,S::Obstructed);
    Bad=E; Bad.Clearance=static_cast<EClearance>(9); Reject(Bad,S::MissingEvidence);
    Bad=E; Bad.Ground[4].Hit=false; Reject(Bad,S::InvalidGround);
    Bad=E; Bad.Ground[4].HeightCm=std::numeric_limits<double>::quiet_NaN(); Reject(Bad,S::InvalidGround);
    Bad=E; Bad.Ground[4].HeightCm=-50; Reject(Bad,S::InvalidGround);
    Bad=E; Bad.Ground[0].HeightCm=-44; Bad.Ground[8].HeightCm=-16; Reject(Bad,S::InvalidGround);
    Reject(E,S::InsufficientWood,7);
    assert(CommitPaidBuild(O,F,8,E,[](int){return false;}).Status==S::PaymentRejected);
    assert(O.FoundationCount()==0 && Wood==8);
    assert(CommitPaidBuild(O,F,Wood,E,Debit).Status==S::Success);
    assert(O.FoundationCount()==1 && Wood==0 && Charges==1);
    assert(CommitPaidBuild(O,F,Wood,E,Debit).Status==S::PlacementRejected && Charges==1);
    F.Action=A::Remove;
    assert(CommitPaidBuild(O,F,Wood,{},Debit).Status==S::Success);
    assert(O.FoundationCount()==0 && Wood==0 && Charges==1);

    // Every piece paid via the same transactional interface.
    Wood=98; Charges=0;
    auto Place=[&](P Kind,FPoint3 Target)
    {
        FBuildRequest B{Kind,A::Place,{150,150,160},Target};
        assert(CommitPaidBuild(O,B,Wood,EvidenceFor(B),Debit).Status==S::Success);
    };
    for(int X=0;X<2;++X)
        for(int Y=0;Y<2;++Y) Place(P::Foundation,{300.0*X,300.0*Y,0});
    for(int I=0;I<2;++I)
    {
        Place(P::Wall,{300.0*I,450,125});
        Place(I==0?P::DoorFrame:P::Wall,{300.0*I,-150,125});
        Place(P::Wall,{-150,300.0*I,125});
        Place(I==1?P::WindowFrame:P::Wall,{450,300.0*I,125});
    }
    for(int X=0;X<2;++X)
        for(int Y=0;Y<2;++Y) Place(P::Roof,{300.0*X,300.0*Y,250});
    assert(Wood==0 && Charges==16 && O.FoundationCount()==4 && O.EdgeCount()==8 && O.RoofCount()==4);
    FBuildRequest UnsupportedRemoval{P::DoorFrame,A::Remove,{0,0,160},{0,-150,125}};
    assert(CommitPaidBuild(O,UnsupportedRemoval,Wood,{},Debit).Placement==EBuildStatus::WouldRemoveSupport);
    assert(Charges==16 && O.EdgeCount()==8);
    std::cout << "PASS: 10 rejected conditions, no preview debit, failed payment rollback, no removal refund; full house costs 98 Wood in 16 charges\n";
}
