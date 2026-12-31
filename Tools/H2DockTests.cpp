#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingFurnishingDetails.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingClaims.h"
#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingSettlement.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    const FCell Tile{0,0};
    const FDockWaterCells Water{Tile};
    const auto Clear=[](FBox){return true;};
    for(auto Kind:{EFurniture::DockNorth,EFurniture::DockEast,EFurniture::DockSouth,EFurniture::DockWest})
    {
        const auto Side=DockBankSide(Kind);
        FCell Bank,Far;
        assert(TryAdjacent(Tile,Side,Bank) && TryAdjacent(Tile,OppositeSide(Side),Far));
        FOccupancy L;
        FFurnishings F,Out;
        const FFurnishRequest R{Kind,EBuildAction::Place,{0,0,45},{0,0,45}};
        assert(PrepareFurnish(L.Capture(),F,R,16,Clear,Out,Water).Status==EFurnishStatus::Unsupported);
        assert(L.AddFoundation(Bank)==EPlacementResult::Success);
        const auto Snapshot=L.Capture();
        assert(PrepareFurnish(Snapshot,F,R,16,Clear,Out).Status==EFurnishStatus::Unsupported);
        assert(PrepareFurnish(Snapshot,F,R,16,Clear,Out,FDockWaterCells{Far}).Status==EFurnishStatus::Unsupported);
        assert(PrepareFurnish(Snapshot,F,R,15,Clear,Out,Water).Status==EFurnishStatus::InsufficientWood);
        assert(PrepareFurnish(Snapshot,F,R,16,[](FBox){return false;},Out,Water).Status==EFurnishStatus::Blocked);
        assert(F.empty() && Out.empty());
        int Debited=0,Published=0,Discarded=0;
        auto Stage=[](const FFurnishings&){return true;};
        auto Debit=[&](int Amount){Debited+=Amount;return true;};
        auto Publish=[&](){++Published;};
        auto Discard=[&](){++Discarded;};
        assert(CommitFurnish(Snapshot,F,R,16,Clear,[](const FFurnishings&){return false;},Discard,Debit,Publish,Water).Status==EFurnishStatus::StageRejected);
        assert(F.empty() && Debited==0 && Published==0 && Discarded==1);
        assert(CommitFurnish(Snapshot,F,R,16,Clear,Stage,Discard,[](int){return false;},Publish,Water).Status==EFurnishStatus::PaymentRejected);
        assert(F.empty() && Debited==0 && Published==0 && Discarded==2);
        assert(CommitFurnish(Snapshot,F,R,16,Clear,Stage,Discard,Debit,Publish,Water).Status==EFurnishStatus::Success);
        assert(F.size()==1 && Debited==16 && Published==1);
        assert(ValidateFurnishings(Snapshot,F) && ValidateDockWater(F,Water) && !ValidateDockWater(F,{}));
        assert(PrepareFurnish(Snapshot,F,R,16,Clear,Out,Water).Status==EFurnishStatus::Occupied);
        std::vector<FBox> Boxes;
        assert(TryFurnitureGeometry(Tile,Kind,Boxes) && Boxes.size()==3);
        assert(Boxes[0].Z+Boxes[0].SizeZ/2==0);
        const bool AlongX=Side==ESide::East || Side==ESide::West;
        assert(Boxes[0].SizeX==(AlongX?300:150));
        for(const auto& B:Boxes)
            assert(std::abs(B.X)+B.SizeX/2<=150 && std::abs(B.Y)+B.SizeY/2<=150);
        std::vector<FTierBox> Details;
        assert(TryAppendFurnishingDetails(Snapshot,F,{}, {},Details) && Details.size()==14);
        std::vector<FSettlementGroup> Groups;
        assert(TryAnalyzeSettlement(Snapshot,Groups,F) && Groups.size()==1 && Groups[0].FoundationTiles==1);
        std::vector<FUtilityGroup> Utilities;
        assert(TryAnalyzeUtilities(Snapshot,F,true,Utilities));
        FCell Connected;
        assert(!TryConnectedFoundation(L,F,Bank,OppositeSide(Side),Connected));
        const FFurnishRequest Chain{Kind,EBuildAction::Place,{Far.X*CellSizeCm,Far.Y*CellSizeCm,45},{Far.X*CellSizeCm,Far.Y*CellSizeCm,45}};
        assert(PrepareFurnish(Snapshot,F,Chain,16,Clear,Out,FDockWaterCells{Tile,Far}).Status==EFurnishStatus::Unsupported);
        FClaims Claims;Claims.Enabled=true;Claims.Owners[Bank]=2;
        assert(!CanEditClaimFurniture(Claims,R,1) && CanEditClaimFurniture(Claims,R,2));
        assert(L.AddFoundation(Far)==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
        assert(L.RemoveFoundation(Far)==EPlacementResult::Success);
        assert(L.AddFoundation(Tile)==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
        assert(L.RemoveFoundation(Tile)==EPlacementResult::Success);
        assert(L.AddEdge(Bank,OppositeSide(Side),EEdgePart::Wall)==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
        assert(L.RemoveEdge(Bank,OppositeSide(Side))==EPlacementResult::Success);
        assert(L.RemoveFoundation(Bank)==EPlacementResult::Success && !ValidateFurnishings(L.Capture(),F));
        auto Remove=R;Remove.Action=EBuildAction::Remove;
        assert(CommitFurnish(Snapshot,F,Remove,0,Clear,Stage,Discard,Debit,Publish,Water).Status==EFurnishStatus::Success);
        assert(F.empty() && Debited==16 && Published==2);
    }
    FDockWaterCells TooMany;
    for(int X=0;X<=static_cast<int>(MaxDockWaterCells);++X) TooMany.insert({X%25,X/25});
    assert(!ValidateDockWater({},TooMany));
    assert(!ValidateDockWater({},FDockWaterCells{{999999,0}}));
    std::cout<<"PASS: four dock orientations, designated water, one bank, clearance, material rollback, claims, geometry, no bridge chaining, restore evidence\n";
}
