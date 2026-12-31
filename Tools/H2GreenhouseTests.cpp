#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingFurnishingDetails.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy L;
    for(int X=0;X<3;++X) assert(L.AddFoundation({X,0})==EPlacementResult::Success);
    const auto S=L.Capture();
    FFurnishings F{{{0,0},{EFurniture::WaterTank,{},30,0}}};
    FFurnishRequest R{EFurniture::Greenhouse,EBuildAction::Place,{300,0,45},{300,0,45}};
    FFurnishings Next;
    const auto Clear=[](const FBox&){return true;};
    assert(PrepareFurnish(S,F,R,23,Clear,Next).Status==EFurnishStatus::InsufficientWood);
    assert(PrepareFurnish(S,F,R,24,[](const FBox&){return false;},Next).Status==EFurnishStatus::Blocked);
    int Debit=0,Discard=0,Publish=0;
    assert(CommitFurnish(S,F,R,24,Clear,[](const FFurnishings&){return false;},[&](){++Discard;},
        [&](int C){Debit+=C;return true;},[&](){++Publish;}).Status==EFurnishStatus::StageRejected);
    assert(F.size()==1 && Debit==0 && Discard==1);
    assert(CommitFurnish(S,F,R,24,Clear,[](const FFurnishings&){return true;},[&](){++Discard;},
        [&](int C){Debit+=C;return true;},[&](){++Publish;}).Status==EFurnishStatus::Success);
    assert(Debit==24 && Publish==1 && F.at({1,0}).Kind==EFurniture::Greenhouse);
    F.emplace(FCell{2,0},FFurnitureRecord{EFurniture::Planter,{}});
    std::vector<FBox> Frame,Cover,All;
    assert(TryGreenhouseGeometry({1,0},Frame,Cover) && Frame.size()==9 && Cover.size()==5);
    assert(TryFurnitureGeometry({1,0},EFurniture::Greenhouse,All) && All.size()==Frame.size()+Cover.size());
    for(const auto& B:All) assert(ValidVisualBox(B) && std::abs(B.X-300)+B.SizeX/2<150 &&
        std::abs(B.Y)+B.SizeY/2<150 && B.Z-B.SizeZ/2>=0);
    std::vector<FTierBox> Details;
    assert(TryAppendFurnishingDetails(S,F,{}, {},Details) && !Details.empty());
    FUtilityNetwork N;N.Explicit=true;N.Separate=true;
    FWallKey Link;assert(TryWallKey({0,0},ESide::East,Link));
    N.Links.insert(Link); // power-only cannot irrigate
    FWaterStep W;assert(TryAdvanceWater(S,F,false,W,N) && W.Consumed==0);
    N.WaterLinks.insert(Link);
    assert(TryAdvanceWater(S,F,false,W,N,false) && W.Consumed==0 && F.at({1,0}).Growth==0);
    for(int I=1;I<=MatureGrowth;++I)
    {
        assert(TryAdvanceWater(S,F,false,W,N,true) && W.Consumed==TestGreenhouseDemand && W.GreenhousesGrown==1);
        assert(F.at({1,0}).Growth==I && F.at({2,0}).Growth==0);
    }
    assert(F.at({0,0}).Water==30-3*TestGreenhouseDemand);
    assert(TryAdvanceWater(S,F,false,W,N,true) && W.Consumed==0);
    std::vector<FUtilityGroup> G;
    assert(TryAnalyzeUtilities(S,F,true,G,N));
    int Greenhouses=0,Mature=0;
    for(const auto& Group:G){Greenhouses+=Group.Greenhouses;Mature+=Group.MatureGreenhouses;}
    assert(Greenhouses==1 && Mature==1);
    assert(!TryHarvestPlanter(F,{1,0},[](int){return false;}) && F.at({1,0}).Growth==3);
    int Harvest=0;assert(TryHarvestPlanter(F,{1,0},[&](int Amount){Harvest+=Amount;return true;}));
    assert(Harvest==TestHarvestYield && F.at({1,0}).Growth==0 && !TryHarvestPlanter(F,{1,0},[](int){return true;}));
    // Covering the greenhouse with a structural roof invalidates layout before publishing.
    auto Roofed=MakeDemoHouse(true);
    FFurnishings Covered{{{1,0},{EFurniture::Greenhouse,{}}}};
    assert(!ValidateFurnishings(Roofed,Covered));
    FOccupancy RoofLayout;assert(RoofLayout.Restore(Roofed)==ERestoreResult::Success);
    FUpperStorey U;U.Furniture=Covered;
    FOccupancy Virtual;assert(!TryMakeUpperLayout(Roofed,{},U,Virtual));
    auto Invalid=F;Invalid.at({1,0}).Stock[0]=1;
    assert(!ValidateFurnishings(S,Invalid));
    R.Action=EBuildAction::Remove;
    assert(PrepareFurnish(S,F,R,0,Clear,Next).Status==EFurnishStatus::Success && Next.count({1,0})==0);
    std::cout<<"PASS: greenhouse placement, exact frame/cover geometry, separate irrigation, daylight, growth/harvest rollback, roof and upper restrictions\n";
}
