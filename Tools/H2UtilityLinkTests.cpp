#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUtilities.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy L;
    for(int X=0;X<4;++X) assert(L.AddFoundation({X,0})==EPlacementResult::Success);
    auto S=L.Capture();
    FFurnishings F;
    F.emplace(FCell{0,0},FFurnitureRecord{EFurniture::SolarPanel,{}});
    F.emplace(FCell{1,0},FFurnitureRecord{EFurniture::Lamp,{}});
    F.emplace(FCell{2,0},FFurnitureRecord{EFurniture::WaterTank,{},20,0});
    F.emplace(FCell{3,0},FFurnitureRecord{EFurniture::Planter,{}});
    FUtilityNetwork N;N.Explicit=true;
    std::vector<FUtilityGroup> G;
    assert(TryAnalyzeUtilities(S,F,true,G) && G.size()==1 && G[0].PoweredLamps.size()==1);
    assert(TryAnalyzeUtilities(S,F,true,G,N) && G.size()==4 && G[1].PoweredLamps.empty());
    FWaterStep W;
    assert(TryAdvanceWater(S,F,false,W,N) && W.Consumed==0);
    FBuildRequest R{EBuildPart::Wall,EBuildAction::Place,{150,0,125},{150,0,125}};
    int Debit=0,Discard=0,Publish=0;
    bool AllowStage=false,AllowDebit=true;
    auto Edit=[&](int Wood)
    {
        return CommitUtilityLink(S,N,R,Wood,[&](const FUtilityNetwork& Candidate){assert(ValidateUtilityNetwork(S,Candidate));return AllowStage;},
            [&](){++Discard;},[&](int Cost){if(!AllowDebit)return false;Debit+=Cost;return true;},[&](){++Publish;});
    };
    assert(Edit(1)==EUtilityLinkStatus::InsufficientWood);
    assert(Edit(2)==EUtilityLinkStatus::StageRejected && N.Links.empty() && Debit==0);
    AllowStage=true;AllowDebit=false;
    assert(Edit(2)==EUtilityLinkStatus::PaymentRejected && N.Links.empty() && Discard==2);
    AllowDebit=true;
    assert(Edit(2)==EUtilityLinkStatus::Success && N.Links.size()==1 && Debit==2 && Publish==1);
    assert(Edit(2)==EUtilityLinkStatus::Duplicate);
    assert(TryAnalyzeUtilities(S,F,true,G,N) && G.size()==3 && G[0].PoweredLamps.size()==1);
    R.Target=R.Source={750,0,125};
    assert(Edit(2)==EUtilityLinkStatus::Success && N.Links.size()==2);
    assert(TryAdvanceWater(S,F,false,W,N) && W.Consumed==10 && F.at({3,0}).Growth==1);
    R.Target=R.Source={1050,0,125};
    assert(Edit(2)==EUtilityLinkStatus::Unsupported);
    // Removing a linked foundation must first unlink.
    assert(L.RemoveFoundation({0,0})==EPlacementResult::Success);
    assert(!ValidateUtilityNetwork(L.Capture(),N));
    R.Target=R.Source={150,0,125};R.Action=EBuildAction::Remove;
    assert(Edit(0)==EUtilityLinkStatus::Success && Debit==4 && N.Links.size()==1);
    assert(ValidateUtilityNetwork(L.Capture(),N));
    assert(TryAnalyzeUtilities(S,F,true,G,N) && G[1].PoweredLamps.empty());
    FUtilityNetwork Bad=N;Bad.Explicit=false;
    assert(!ValidateUtilityNetwork(S,Bad));
    auto Wrong=N;Wrong.Links.insert({{0,0},static_cast<EAxis>(255)});
    assert(!ValidateUtilityNetwork(S,Wrong));
    std::cout<<"PASS: explicit conduit isolation, staged costs, power/water network split, support guard and invalid records\n";
}
