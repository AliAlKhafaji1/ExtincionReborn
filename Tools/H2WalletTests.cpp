#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingTestWallet.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingStaging.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FTestWallet W{{100,50,25}};
    assert(W.IsValid() && W.Count(EStoredResource::Stone)==50);
    FFurnishings F;
    F.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Chest,{}});
    assert(TransferTestWallet(F,W,{0,0},EStoredResource::Wood,30,true)==EStorageStatus::Success);
    assert(W.Count(EStoredResource::Wood)==70 && F.begin()->second.Stock[0]==30);
    assert(TransferTestWallet(F,W,{0,0},EStoredResource::Metal,26,true)==EStorageStatus::InventoryRejected);
    assert(W.Count(EStoredResource::Metal)==25 && F.begin()->second.Stock[2]==0);
    assert(TransferTestWallet(F,W,{0,0},EStoredResource::Wood,10,false)==EStorageStatus::Success);
    assert(W.Count(EStoredResource::Wood)==80 && F.begin()->second.Stock[0]==20);
    const auto SavedWallet=W;const auto SavedFurniture=F;
    assert(W.Change(EStoredResource::Wood,10,true));
    assert(TransferTestWallet(F,W,{0,0},EStoredResource::Stone,5,true)==EStorageStatus::Success);
    W=SavedWallet;F=SavedFurniture;
    assert(W.Count(EStoredResource::Wood)==80 && W.Count(EStoredResource::Stone)==50 && F.begin()->second.Stock[0]==20 && F.begin()->second.Stock[1]==0);
    FTestWallet Near{{TestWalletCap,0,0}};
    assert(TransferTestWallet(F,Near,{0,0},EStoredResource::Wood,1,false)==EStorageStatus::InventoryRejected);
    assert(F.begin()->second.Stock[0]==20 && Near.Amounts[0]==TestWalletCap);
    FTestWallet Bad{{-1,0,0}};
    assert(!Bad.IsValid() && !Bad.Change(EStoredResource::Wood,1,false));
    assert(!W.Change(static_cast<EStoredResource>(99),1,true));
    assert(!W.Change(EStoredResource::Wood,0,true));
    FOccupancy L;
    FBuildRequest R{EBuildPart::Foundation,EBuildAction::Place,{0,0,0},{0,0,0}};
    FBuildEvidence E;E.Part=R.Part;E.HasAnchor=true;E.Anchor=R.Target;E.Clearance=EClearance::Clear;E.Ground.fill({true,-FoundationDepthCm});
    int Before=W.Count(EStoredResource::Wood);
    auto Debit=[&](int Amount){return W.Change(EStoredResource::Wood,Amount,true);};
    assert(CommitStagedBuild(L,R,Before,E,[](const FOccupancySnapshot&){return false;},[](){},Debit,[](){}).Status==ETransactionStatus::WorldStageRejected);
    assert(W.Count(EStoredResource::Wood)==Before);
    assert(CommitStagedBuild(L,R,Before,E,[](const FOccupancySnapshot&){return true;},[](){},Debit,[](){}).Status==ETransactionStatus::Success);
    assert(W.Count(EStoredResource::Wood)==Before-8 && L.FoundationCount()==1);
    std::cout<<"PASS: isolated wallet, chest conservation, bounded resource accounting, snapshot restoration and staged debit\n";
}
