#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingClaims.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy L;
    for(const FCell C: {FCell{0,0},FCell{1,0},FCell{3,0},FCell{4,0}})
        assert(L.AddFoundation(C)==EPlacementResult::Success);
    auto S=L.Capture();
    FFurnishings F;
    FClaims Claims,Next;Claims.Enabled=true;
    assert(PrepareSettlementClaim(S,F,Claims,{0,0},1,false,Next));
    Claims=Next;
    assert(Claims.Owners.size()==2 && ClaimOwner(Claims,{1,0})==1 && ClaimOwner(Claims,{3,0})==0);
    assert(!PrepareSettlementClaim(S,F,Claims,{0,0},2,false,Next));
    assert(!PrepareSettlementClaim(S,F,Claims,{0,0},2,true,Next));
    assert(PrepareSettlementClaim(S,F,Claims,{3,0},2,false,Next));
    Claims=Next;
    FBuildRequest Wall{EBuildPart::Wall,EBuildAction::Place,{150,0,125},{150,0,125}};
    assert(CanEditClaimBuild(Claims,Wall,1) && !CanEditClaimBuild(Claims,Wall,2));
    FBuildRequest Foundation{EBuildPart::Foundation,EBuildAction::Place,{600,0,0},{600,0,0}};
    assert(!CanEditClaimBuild(Claims,Foundation,1) && !CanEditClaimBuild(Claims,Foundation,2));
    FFurnishRequest Chest{EFurniture::Chest,EBuildAction::Place,{0,0,45},{0,0,45}};
    assert(CanEditClaimFurniture(Claims,Chest,1) && !CanEditClaimFurniture(Claims,Chest,2));
    FFurnishRequest Bridge{EFurniture::BridgeEastWest,EBuildAction::Place,{600,0,45},{600,0,45}};
    assert(!CanEditClaimFurniture(Claims,Bridge,1) && !CanEditClaimFurniture(Claims,Bridge,2));
    assert(!CanEditClaimBuild(Claims,Wall,0));
    // A malformed mixed-owner group cannot be claimed or released by either actor.
    F.emplace(FCell{2,0},FFurnitureRecord{EFurniture::BridgeEastWest,{}});
    assert(!PrepareSettlementClaim(S,F,Claims,{0,0},1,true,Next));
    assert(!PrepareSettlementClaim(S,F,Claims,{3,0},2,false,Next));
    F.clear();
    assert(PrepareSettlementClaim(S,F,Claims,{3,0},2,true,Next));
    Claims=Next;assert(Claims.Owners.size()==2);
    // Expand own group, new tiles are unclaimed until explicitly re-claimed.
    assert(CanEditClaimBuild(Claims,Foundation,1));
    assert(L.AddFoundation({2,0})==EPlacementResult::Success);
    S=L.Capture();
    assert(ClaimOwner(Claims,{2,0})==0);
    assert(PrepareSettlementClaim(S,F,Claims,{0,0},1,false,Next) && Next.Owners.size()==5);
    Claims=Next;
    assert(L.RemoveFoundation({0,0})==EPlacementResult::Success);
    assert(!ValidateClaims(L.Capture(),Claims));
    Claims=RetainClaims(L.Capture(),Claims);
    assert(ValidateClaims(L.Capture(),Claims) && Claims.Owners.size()==4);
    auto Bad=Claims;Bad.Owners.begin()->second=3;
    assert(!ValidateClaims(L.Capture(),Bad));
    FClaims Off;
    assert(CanEditClaimBuild(Off,Wall,0) && !PrepareSettlementClaim(S,F,Off,{1,0},1,false,Next));
    std::cout<<"PASS: isolated claim groups, foreign build/storage/bridge checks, claim conflicts, release, expansion and record pruning\n";
}
