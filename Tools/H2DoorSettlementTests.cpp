#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingSettlement.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto House=MakeDemoHouse(true);
    FClosedDoors Closed,Next;
    const FBuildRequest R{EBuildPart::DoorFrame,EBuildAction::Place,{0,-150,125},{0,-150,125}};
    int Checks=0;
    assert(!PrepareDoorToggle(House,Closed,R,[&](FBox){++Checks;return false;},Next));
    assert(Next.empty() && Checks==1);
    assert(PrepareDoorToggle(House,Closed,R,[&](FBox B){++Checks;return B.SizeX==98 && B.SizeY==8;},Next));
    Closed=Next;
    std::vector<FBox> Panels;
    assert(TryDoorGeometry(House,Closed,Panels) && Panels.size()==1);
    assert(PrepareDoorToggle(House,Closed,R,[&](FBox){++Checks;return false;},Next));
    assert(Next.empty() && Checks==2);
    auto Invalid=Closed;Invalid.insert({{10,10},EAxis::AlongX});
    assert(!TryDoorGeometry(House,Invalid,Panels) && Panels.size()==1);
    assert(RetainExistingDoors({},Closed).empty());
    std::vector<FSettlementGroup> Groups;
    assert(TryAnalyzeSettlement(House,Groups) && Groups.size()==1);
    assert(Groups[0].FoundationTiles==4 && Groups[0].AreaSquareMeters()==36 &&
        Groups[0].IsCovered() && Groups[0].HasCompleteExteriorFrames() && Groups[0].ExteriorEntrances==1);
    FOccupancy Layout;
    assert(Layout.Restore(House)==ERestoreResult::Success);
    assert(Layout.AddFoundation({10,10})==EPlacementResult::Success);
    assert(Layout.AddFoundation({11,10})==EPlacementResult::Success);
    assert(TryAnalyzeSettlement(Layout.Capture(),Groups) && Groups.size()==2);
    assert(Groups[1].FoundationTiles==2 && Groups[1].ExteriorOpenEdges==6 && !Groups[1].IsCovered());
    auto Bad=House;Bad.Foundations.push_back(House.Foundations[0]);
    assert(!TryAnalyzeSettlement(Bad,Groups) && Groups.size()==2);
    std::cout<<"PASS: door collision gate, reopen, invalid state, deterministic settlement groups and exterior counts\n";
}
