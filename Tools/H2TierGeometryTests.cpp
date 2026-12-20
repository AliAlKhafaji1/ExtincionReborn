#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingTierGeometry.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    const auto House=MakeDemoHouse(true);
    FUpgradeState State;
    const FBuildRequest R{EBuildPart::Foundation,EBuildAction::Place,{0,0,0},{0,0,0}};
    std::vector<int> Order;
    auto Stage=[&](const FUpgradeState& Candidate){Order.push_back(1);return Candidate.size()==1;};
    auto Discard=[&](){Order.push_back(2);};
    auto Debit=[&](EBuildTier Tier,int Cost){Order.push_back(3);return Tier==EBuildTier::Stone && Cost==16;};
    auto Publish=[&](){Order.push_back(4);assert(State.size()==1);};
    auto FailStage=[&](const FUpgradeState&){Order.push_back(1);return false;};
    assert(CommitStagedUpgrade(House,State,R,16,24,FailStage,Discard,Debit,Publish).Status==EUpgradeStatus::WorldStageRejected);
    assert((Order==std::vector<int>{1,2}) && State.empty());
    Order.clear();
    assert(CommitStagedUpgrade(House,State,R,16,24,Stage,Discard,[&](EBuildTier,int){Order.push_back(3);return false;},Publish).Status==EUpgradeStatus::PaymentRejected);
    assert((Order==std::vector<int>{1,3,2}) && State.empty());
    Order.clear();
    assert(CommitStagedUpgrade(House,State,R,16,24,Stage,Discard,Debit,Publish).Status==EUpgradeStatus::Success);
    assert((Order==std::vector<int>{1,3,4}));
    FClosedDoors Closed{{{0,-1},EAxis::AlongX}};
    State.emplace(FPieceKey{EBuildPart::DoorFrame,{0,-1},EAxis::AlongX},EBuildTier::Metal);
    std::vector<FTierBox> Boxes;
    assert(TryBuildTierGeometry(House,Closed,State,Boxes));
    assert(Boxes.size()==22);
    int Stone=0,Metal=0,Wood=0;
    for(const auto& Box:Boxes)
    {
        if(Box.Tier==EBuildTier::Stone) ++Stone;
        else if(Box.Tier==EBuildTier::Metal) ++Metal;
        else ++Wood;
    }
    assert(Stone==1 && Metal==4 && Wood==17);
    std::vector<FBox> Original;
    assert(TryBuildGeometry(House,Original) && Original.size()==21);
    for(std::size_t I=0;I<Original.size();++I)
    {
        const auto A=Original[I],B=Boxes[I].Box;
        assert(A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.SizeX==B.SizeX && A.SizeY==B.SizeY && A.SizeZ==B.SizeZ);
    }
    State.emplace(FPieceKey{EBuildPart::Roof,{99,99}},EBuildTier::Stone);
    assert(!TryBuildTierGeometry(House,Closed,State,Boxes) && Boxes.size()==22);
    std::cout<<"PASS: stage/debit/publish order, rollback, tier partitions, unchanged geometry and invalid tier records\n";
}
