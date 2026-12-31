#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUtilities.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    FOccupancy Layout;
    for(int X=0;X<8;++X) assert(Layout.AddFoundation({X,0})==EPlacementResult::Success);
    assert(Layout.AddFoundation({11,0})==EPlacementResult::Success);
    const auto S=Layout.Capture();
    FFurnishings Furniture,Next;
    Furniture.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Generator,{}});
    Furniture.emplace(FCell{1,0},FFurnitureRecord{EFurniture::Generator,{}});
    Furniture.emplace(FCell{2,0},FFurnitureRecord{EFurniture::SolarPanel,{}});
    for(int X=3;X<8;++X) Furniture.emplace(FCell{X,0},FFurnitureRecord{EFurniture::Lamp,{}});
    Furniture.emplace(FCell{11,0},FFurnitureRecord{EFurniture::Lamp,{}});
    int Debit=0,Discard=0,Publish=0;
    bool AllowStage=false,AllowDebit=true;
    auto Charge=[&](FCell C,int Wood)
    {
        return CommitGeneratorCharge(S,Furniture,C,Wood,
            [&](const FFurnishings& Candidate){assert(Candidate.at(C).Charge==Furniture.at(C).Charge+1);return AllowStage;},
            [&](){++Discard;},[&](int N){if(!AllowDebit)return false;Debit+=N;return true;},[&](){++Publish;});
    };
    assert(Charge({0,0},2)==EGeneratorStatus::InsufficientWood);
    assert(Charge({0,0},3)==EGeneratorStatus::StageRejected && Furniture.at({0,0}).Charge==0);
    AllowStage=true;AllowDebit=false;
    assert(Charge({0,0},3)==EGeneratorStatus::PaymentRejected && Debit==0 && Discard==2);
    AllowDebit=true;
    for(int I=0;I<5;++I) assert(Charge({0,0},3)==EGeneratorStatus::Success);
    assert(Charge({0,0},100)==EGeneratorStatus::Full && Debit==15 && Publish==5);
    assert(Charge({1,0},3)==EGeneratorStatus::Success);
    std::vector<FUtilityGroup> Groups;
    assert(TryAnalyzeUtilities(S,Furniture,true,Groups) && Groups.size()==2);
    assert(Groups[0].SolarAvailable==2 && Groups[0].PowerAvailable==8 && Groups[0].PoweredLamps.size()==5);
    assert(Groups[1].PoweredLamps.empty());
    FPowerStep Step;
    assert(PreparePowerStep(S,Furniture,true,Next,Step));
    assert(Step.ChargeUsed==1 && Next.at({0,0}).Charge==4 && Next.at({1,0}).Charge==1);
    assert(Furniture.at({0,0}).Charge==5);
    Furniture=Next;
    assert(PreparePowerStep(S,Furniture,false,Next,Step));
    assert(Step.ChargeUsed==2 && Step.PoweredBefore==5 && Step.PoweredAfter==3);
    assert(Next.at({0,0}).Charge==3 && Next.at({1,0}).Charge==0);
    // No demand means no charge consumption.
    for(int X=3;X<8;++X) Furniture.erase({X,0});
    assert(PreparePowerStep(S,Furniture,false,Next,Step) && Step.ChargeUsed==0);
    Furniture.at({0,0}).Charge=6;
    assert(!PreparePowerStep(S,Furniture,false,Next,Step));
    Furniture.at({0,0}).Charge=0;Furniture.at({2,0}).Charge=1;
    assert(!ValidateFurnishings(S,Furniture));
    assert(HasGeneratorCharge(Furniture));
    std::cout<<"PASS: generator capacity, staged charge, rollback, solar priority, isolated demand and deterministic reserve consumption\n";
}
