#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingFurnishings.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingAim.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    const auto House=MakeDemoHouse(true);
    FFurnishings F;
    FFurnishRequest R{EFurniture::Chest,EBuildAction::Place,{0,0,45},{0,0,45}};
    auto Clear=[](FBox){return true;};
    auto Block=[](FBox){return false;};
    auto Stage=[](const FFurnishings&){return true;};
    int Wood=12,Discarded=0,Published=0;
    auto Discard=[&](){++Discarded;};
    auto Debit=[&](int Amount){Wood-=Amount;return true;};
    auto Publish=[&](){++Published;};
    assert(CommitFurnish(House,F,R,Wood,Block,Stage,Discard,Debit,Publish).Status==EFurnishStatus::Blocked);
    assert(Wood==12 && F.empty() && Published==0);
    assert(CommitFurnish(House,F,R,Wood,Clear,[](const FFurnishings&){return false;},Discard,Debit,Publish).Status==EFurnishStatus::StageRejected);
    assert(Wood==12 && F.empty() && Discarded==1);
    assert(CommitFurnish(House,F,R,Wood,Clear,Stage,Discard,[](int){return false;},Publish).Status==EFurnishStatus::PaymentRejected);
    assert(Wood==12 && F.empty() && Discarded==2);
    assert(CommitFurnish(House,F,R,Wood,Clear,Stage,Discard,Debit,Publish).Status==EFurnishStatus::Success);
    assert(Wood==0 && F.size()==1 && Published==1);
    FFurnishings Candidate;
    assert(PrepareFurnish(House,F,R,100,Clear,Candidate).Status==EFurnishStatus::Occupied);
    auto Far=R;Far.Source=Far.Target={900,900,45};
    assert(PrepareFurnish(House,F,Far,100,Clear,Candidate).Status==EFurnishStatus::Unsupported);
    int Inventory=100;
    auto Transfer=[&](EStoredResource,int N,bool In){if(In && Inventory<N)return false;Inventory+=In?-N:N;return true;};
    assert(TransferStorage(F,{0,0},EStoredResource::Stone,100,true,Transfer)==EStorageStatus::Success);
    assert(Inventory==0 && HasFurnitureStock(F));
    assert(TransferStorage(F,{0,0},EStoredResource::Wood,1,true,Transfer)==EStorageStatus::Full);
    R.Action=EBuildAction::Remove;
    assert(PrepareFurnish(House,F,R,100,Clear,Candidate).Status==EFurnishStatus::NotEmpty);
    assert(TransferStorage(F,{0,0},EStoredResource::Stone,10,false,[](EStoredResource,int,bool){return false;})==EStorageStatus::InventoryRejected);
    assert(F.begin()->second.Stock[1]==100 && Inventory==0);
    assert(TransferStorage(F,{0,0},EStoredResource::Wood,1,false,Transfer)==EStorageStatus::InsufficientStock);
    assert(TransferStorage(F,{0,0},EStoredResource::Stone,100,false,Transfer)==EStorageStatus::Success);
    assert(Inventory==100 && !HasFurnitureStock(F));
    assert(CommitFurnish(House,F,R,0,Clear,Stage,Discard,Debit,Publish).Status==EFurnishStatus::Success);
    assert(F.empty() && Wood==0);
    FFurnishRequest Table{EFurniture::Table,EBuildAction::Place,{300,0,45},{300,0,45}};
    assert(PrepareFurnish(House,F,Table,20,Clear,Candidate).Status==EFurnishStatus::Success);
    assert(ValidateFurnishings(House,Candidate));
    assert(!ValidateFurnishings({},Candidate));
    assert(TransferStorage(Candidate,{1,0},EStoredResource::Metal,1,true,Transfer)==EStorageStatus::Missing);
    std::vector<FBox> Boxes;
    assert(TryFurnitureGeometry({1,0},EFurniture::Table,Boxes) && Boxes.size()==5);
    assert(TryFurnitureGeometry({1,0},EFurniture::Bed,Boxes) && Boxes.size()==2);
    assert(TryFurnitureGeometry({1,0},EFurniture::Chest,Boxes) && Boxes.size()==1);
    FPoint3 Aim;
    assert(TryAimAtPlane(FurnitureAnchorZ,{0,0,160},{0,0,-1},Aim) && Aim.Z==FurnitureAnchorZ);
    std::cout<<"PASS: furnishing support, costs, bounds, staged rollback, storage conservation, full/empty, save guard and aim\n";
}
