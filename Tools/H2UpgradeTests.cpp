#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUpgrades.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto House=MakeDemoHouse(true);
    FUpgradeState State;
    const FBuildRequest R{EBuildPart::Foundation,EBuildAction::Place,{0,0,0},{0,0,0}};
    int Stone=16,Metal=24,Calls=0;
    auto Debit=[&](EBuildTier Resource,int Cost){++Calls;auto& N=Resource==EBuildTier::Stone?Stone:Metal;N-=Cost;return true;};
    assert(TryUpgradePiece(House,State,R,15,Metal,Debit).Status==EUpgradeStatus::InsufficientResource && Calls==0);
    assert(TryUpgradePiece(House,State,R,Stone,Metal,[](EBuildTier,int){return false;}).Status==EUpgradeStatus::PaymentRejected && State.empty());
    assert(TryUpgradePiece(House,State,R,Stone,Metal,Debit).Status==EUpgradeStatus::Success && Stone==0 && State.size()==1);
    assert(TryUpgradePiece(House,State,R,Stone,Metal,Debit).Status==EUpgradeStatus::Success && Metal==0);
    assert(TryUpgradePiece(House,State,R,Stone,Metal,Debit).Status==EUpgradeStatus::MaxTier && Calls==2);
    assert(ValidateUpgrades(House,State) && RetainUpgrades({},State).empty());
    assert(!ValidateUpgrades({},State));
    const FBuildRequest Door{EBuildPart::DoorFrame,EBuildAction::Place,{0,-150,125},{0,-150,125}};
    auto Wall=Door;Wall.Part=EBuildPart::Wall;
    assert(TryUpgradePiece(House,State,Wall,100,100,Debit).Status==EUpgradeStatus::Missing);
    FPieceKey Key;assert(TryResolvePieceKey(Door,Key) && Key.Cell.Y==-1);
    std::cout<<"PASS: material tier progression, exact resource accounting, failure rollback, canonical piece identity and removal pruning\n";
}
