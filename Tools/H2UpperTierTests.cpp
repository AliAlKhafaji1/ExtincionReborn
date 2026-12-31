#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUpperStorey.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto Base=MakeDemoHouse(true);
    FFurnishings Furniture;
    FUpperStorey Upper,Next;
    FBuildRequest R{EBuildPart::DoorFrame,EBuildAction::Place,{0,150,125},{0,150,125}};
    FBuildEvidence E;
    E.HasAnchor=true;E.Part=R.Part;E.Anchor=R.Target;E.Clearance=EClearance::Clear;
    assert(PrepareUpperBuild(Base,Furniture,Upper,R,20,E,Next).Status==ETransactionStatus::Success);
    Upper=Next;
    assert(PrepareUpperDoorToggle(Base,Furniture,Upper,R,[](const FBox&){return true;},Next));
    Upper=Next;
    int Stage=0,Discard=0,Debit=0,Publish=0;
    bool AllowStage=true,AllowDebit=true;
    auto Upgrade=[&](int Stone,int Metal)
    {
        return CommitUpperUpgrade(Base,Furniture,Upper,R,Stone,Metal,
            [&](const FUpperStorey& C){++Stage;assert(C.ClosedDoors==Upper.ClosedDoors);return AllowStage;},
            [&](){++Discard;},
            [&](EBuildTier Tier,int Cost){assert(Tier!=EBuildTier::Wood);if(!AllowDebit)return false;Debit+=Cost;return true;},
            [&](){++Publish;});
    };
    assert(Upgrade(11,100).Status==EUpgradeStatus::InsufficientResource);
    assert(Stage==0 && Debit==0);
    AllowStage=false;
    assert(Upgrade(100,100).Status==EUpgradeStatus::WorldStageRejected);
    assert(Upper.Upgrades.empty() && Debit==0 && Discard==1);
    AllowStage=true;AllowDebit=false;
    assert(Upgrade(100,100).Status==EUpgradeStatus::PaymentRejected);
    assert(Upper.Upgrades.empty() && Debit==0 && Discard==2);
    AllowDebit=true;
    assert(Upgrade(100,100).Status==EUpgradeStatus::Success && Debit==12);
    std::vector<FTierBox> Boxes;
    assert(TryUpperTierGeometry(Base,Furniture,Upper,Boxes));
    assert(Boxes.size()==4); // 3 frame sections plus panel; no duplicate ground roof
    for(const auto& B:Boxes) assert(B.Tier==EBuildTier::Stone && B.Box.Z>=UpperStoreyZ);
    assert(Upgrade(100,100).Status==EUpgradeStatus::Success && Debit==30 && Publish==2);
    assert(Upgrade(100,100).Status==EUpgradeStatus::MaxTier);
    assert(TryUpperTierGeometry(Base,Furniture,Upper,Boxes));
    for(const auto& B:Boxes) assert(B.Tier==EBuildTier::Metal);
    auto Invalid=Upper;
    Invalid.Upgrades.emplace(FPieceKey{EBuildPart::Foundation,{0,0}},EBuildTier::Stone);
    assert(!TryUpperTierGeometry(Base,Furniture,Invalid,Boxes) && Boxes.size()==4);
    // Unrelated placement retains upgrades and deletion prunes them.
    FBuildRequest Wall{EBuildPart::Wall,EBuildAction::Place,{150,0,125},{150,0,125}};
    E.Part=Wall.Part;E.Anchor=Wall.Target;
    assert(PrepareUpperBuild(Base,Furniture,Upper,Wall,20,E,Next).Status==ETransactionStatus::Success);
    assert(Next.Upgrades.size()==1 && Next.ClosedDoors.size()==1);
    R.Action=EBuildAction::Remove;E.Part=R.Part;E.Anchor=R.Target;
    assert(PrepareUpperBuild(Base,Furniture,Next,R,20,E,Upper).Status==ETransactionStatus::Success);
    assert(Upper.Upgrades.empty() && Upper.ClosedDoors.empty());
    std::cout<<"PASS: upper material tiers, exact cost, staging rollback, panel materials, no double floor and pruning\n";
}
