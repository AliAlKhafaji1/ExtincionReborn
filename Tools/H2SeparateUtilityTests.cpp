#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingFurnishingDetails.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy L;
    for(int X=0;X<4;++X) assert(L.AddFoundation({X,0})==EPlacementResult::Success);
    auto S=L.Capture();
    FFurnishings F{
        {{0,0},{EFurniture::SolarPanel,{}}},
        {{1,0},{EFurniture::Lamp,{}}},
        {{2,0},{EFurniture::WaterTank,{},30,0}},
        {{3,0},{EFurniture::Planter,{}}}
    };
    FUtilityNetwork N;N.Explicit=true;N.Separate=true;
    std::vector<FUtilityGroup> G;
    auto Lit=[&]()
    {
        assert(TryAnalyzeUtilities(S,F,true,G,N));
        std::size_t Lamps=0,Tanks=0,Plants=0;int Power=0;
        for(const auto& P:G){Lamps+=P.PoweredLamps.size();Tanks+=P.TankCells.size();Plants+=P.PlanterCells.size();Power+=P.PowerAvailable;}
        assert(Tanks==1 && Plants==1 && Power==2);
        return Lamps;
    };
    FWaterStep W;assert(Lit()==0 && TryAdvanceWater(S,F,false,W,N) && W.Consumed==0);
    int Cost=0,Discards=0,Publishes=0;bool Stage=true,Debit=true;
    auto Edit=[&](int Edge,EUtilityChannel Channel,EBuildAction Action,int Wood=100){
        FBuildRequest R{EBuildPart::Wall,Action,{Edge*300.0+150,0,125},{Edge*300.0+150,0,125}};
        return CommitUtilityLink(S,N,R,Wood,[&](const FUtilityNetwork& Candidate){assert(ValidateUtilityNetwork(S,Candidate));return Stage;},
            [&](){++Discards;},[&](int C){if(!Debit)return false;Cost+=C;return true;},[&](){++Publishes;},Channel);
    };
    constexpr auto P=EUtilityChannel::Power, Water=EUtilityChannel::Water;
    constexpr auto Add=EBuildAction::Place,Remove=EBuildAction::Remove;
    // Wrong channel cannot operate the other subsystem.
    assert(Edit(0,Water,Add)==EUtilityLinkStatus::Success);
    assert(Edit(2,P,Add)==EUtilityLinkStatus::Success);
    assert(Lit()==0 && TryAdvanceWater(S,F,false,W,N) && W.Consumed==0);
    assert(Edit(0,P,Add,1)==EUtilityLinkStatus::InsufficientWood);
    Stage=false;assert(Edit(0,P,Add)==EUtilityLinkStatus::StageRejected);
    Stage=true;Debit=false;assert(Edit(0,P,Add)==EUtilityLinkStatus::PaymentRejected);
    assert(Discards==2 && Cost==4 && Publishes==2 && Lit()==0);
    Debit=true;
    assert(Edit(0,P,Add)==EUtilityLinkStatus::Success && Lit()==1);
    assert(Edit(0,P,Add)==EUtilityLinkStatus::Duplicate);
    assert(Edit(2,Water,Add)==EUtilityLinkStatus::Success);
    assert(TryAdvanceWater(S,F,false,W,N) && W.Consumed==10 && W.Grown==1 && F.at({3,0}).Growth==1);
    assert(Edit(0,Water,Remove)==EUtilityLinkStatus::Success && Lit()==1);
    assert(Edit(2,Water,Remove)==EUtilityLinkStatus::Success);
    assert(TryAdvanceWater(S,F,false,W,N) && W.Consumed==0 && F.at({3,0}).Growth==1);
    assert(Edit(0,P,Remove)==EUtilityLinkStatus::Success && Lit()==0);
    assert(Cost==8 && Publishes==7);
    assert(Edit(2,Water,Add)==EUtilityLinkStatus::Success);
    assert(L.RemoveFoundation({3,0})==EPlacementResult::Success);
    assert(!ValidateUtilityNetwork(L.Capture(),N));
    auto WaterOnly=N;WaterOnly.Links.clear();
    assert(!ValidateUtilityNetwork(L.Capture(),WaterOnly)); // water alone also rejects deletion
    auto Bad=N;Bad.Separate=false;
    assert(!ValidateUtilityNetwork(S,Bad));Bad=N;Bad.Explicit=false;
    assert(!ValidateUtilityNetwork(S,Bad));
    // Both channels may occupy the same canonical edge without duplicating visuals or gameplay.
    std::vector<FTierBox> Details;
    assert(TryAppendFurnishingDetails(S,{}, {},N,Details) && Details.size()==2);
    assert(Details[0].Tier!=Details[1].Tier && Details[0].Box.Y!=Details[1].Box.Y);
    FUtilityNetwork Legacy;Legacy.Explicit=true;Legacy.Links=N.Links;
    Details.clear();assert(TryAppendFurnishingDetails(S,{}, {},Legacy,Details) && Details.size()==2);
    auto Gen=F;Gen.at({0,0})={EFurniture::Generator,{},0,0,2};
    FPowerStep Step;FFurnishings Next;
    assert(PreparePowerStep(S,Gen,true,Next,Step,N) && Step.ChargeUsed==0);
    assert(Edit(0,P,Add)==EUtilityLinkStatus::Success);
    assert(PreparePowerStep(S,Gen,true,Next,Step,N) && Step.ChargeUsed==1 && Next.at({0,0}).Charge==1);
    assert(Edit(0,static_cast<EUtilityChannel>(255),Add)==EUtilityLinkStatus::Invalid);
    std::cout<<"PASS: isolated power/water graphs, independent payments and rollback, support guards, marker geometry, generator consumption, legacy shared mode\n";
}
