#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUpperStorey.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingTestWallet.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    const auto Base=MakeDemoHouse(true);
    FFurnishings Ground;
    Ground.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Chest,{}});
    FUpperStorey Upper,Next;
    FFurnishRequest R{EFurniture::Chest,EBuildAction::Place,{0,0,45},{0,0,45}};
    auto Clear=[](const FBox&){return true;};
    assert(PrepareUpperFurnish(Base,Ground,Upper,R,11,Clear,Next).Status==EFurnishStatus::InsufficientWood);
    assert(PrepareUpperFurnish(Base,Ground,Upper,R,20,[](const FBox&){return false;},Next).Status==EFurnishStatus::Blocked);
    assert(PrepareUpperFurnish(Base,Ground,Upper,R,20,Clear,Next).Status==EFurnishStatus::Success);
    assert(Upper.Count()==0 && Next.Count()==1);
    int Debit=0,Discard=0,Publish=0;
    assert(CommitUpperFurnish(Base,Ground,Upper,R,20,Clear,[](const FUpperStorey&){return false;},[&](){++Discard;},[&](int N){Debit+=N;return true;},[&](){++Publish;}).Status==EFurnishStatus::StageRejected);
    assert(Upper.Count()==0 && Discard==1 && Debit==0);
    assert(CommitUpperFurnish(Base,Ground,Upper,R,20,Clear,[](const FUpperStorey&){return true;},[&](){++Discard;},[](int){return false;},[&](){++Publish;}).Status==EFurnishStatus::PaymentRejected);
    assert(Upper.Count()==0 && Discard==2 && Publish==0);
    assert(CommitUpperFurnish(Base,Ground,Upper,R,20,Clear,[](const FUpperStorey&){return true;},[&](){++Discard;},[&](int N){Debit+=N;return true;},[&](){++Publish;}).Status==EFurnishStatus::Success);
    assert(Upper.Count()==1 && Debit==12 && Publish==1);
    std::vector<FTierBox> Geometry;
    assert(TryUpperTierGeometry(Base,Ground,Upper,Geometry) && Geometry.size()==1 && Geometry[0].Box.Z==UpperStoreyZ+35);
    FTestWallet Wallet{{100,50,25}};
    assert(TransferTestWallet(Upper.Furniture,Wallet,{0,0},EStoredResource::Wood,5,true)==EStorageStatus::Success);
    assert(Upper.Furniture.at({0,0}).Stock[0]==5 && Ground.at({0,0}).Stock[0]==0);
    R.Action=EBuildAction::Remove;
    assert(PrepareUpperFurnish(Base,Ground,Upper,R,20,Clear,Next).Status==EFurnishStatus::NotEmpty);
    assert(TransferTestWallet(Upper.Furniture,Wallet,{0,0},EStoredResource::Wood,5,false)==EStorageStatus::Success);
    assert(PrepareUpperFurnish(Base,Ground,Upper,R,20,Clear,Next).Status==EFurnishStatus::Success && Next.Count()==0);
    FOccupancy BaseLayout;
    assert(BaseLayout.Restore(Base)==ERestoreResult::Success);
    assert(BaseLayout.RemoveRoof({0,0})==EPlacementResult::Success);
    FOccupancy Check;
    assert(!TryMakeUpperLayout(BaseLayout.Capture(),Ground,Upper,Check));
    assert(BaseLayout.Restore(Base)==ERestoreResult::Success);
    assert(BaseLayout.AddFoundation({-1,0})==EPlacementResult::Success);
    Ground.emplace(FCell{-1,0},FFurnitureRecord{EFurniture::StairEast,{}});
    R.Action=EBuildAction::Place;
    assert(PrepareUpperFurnish(BaseLayout.Capture(),Ground,Next,R,20,Clear,Upper).Status==EFurnishStatus::StageRejected);
    R.Kind=EFurniture::SolarPanel;
    assert(PrepareUpperFurnish(Base,{},Next,R,20,Clear,Upper).Status==EFurnishStatus::Invalid);
    std::cout<<"PASS: supported upper furniture, clearance, rollback, separate chest stock, protected floor and stair landing\n";
}
