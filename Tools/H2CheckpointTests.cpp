#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingCheckpoint.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto P=PlanCheckpoint(0,0);
    assert(P.Read==ECheckpoint::None && P.Write==ECheckpoint::A && P.NextGeneration==1);
    P=PlanCheckpoint(1,0);
    assert(P.Read==ECheckpoint::A && P.Write==ECheckpoint::B && P.NextGeneration==2);
    P=PlanCheckpoint(1,2);
    assert(P.Read==ECheckpoint::B && P.Write==ECheckpoint::A && P.NextGeneration==3);
    P=PlanCheckpoint(0,2); // interrupted A write: still read B
    assert(P.Read==ECheckpoint::B && P.Write==ECheckpoint::A && P.NextGeneration==3);
    P=PlanCheckpoint(9,-1);
    assert(P.Read==ECheckpoint::A && P.Write==ECheckpoint::B && P.NextGeneration==10);
    P=PlanCheckpoint(5,5);
    assert(P.Read==ECheckpoint::A && P.Write==ECheckpoint::B && P.NextGeneration==6);
    P=PlanCheckpoint(INT32_MAX,INT32_MAX-1);
    assert(P.Read==ECheckpoint::A && P.NextGeneration==0);
    std::cout<<"PASS: A/B checkpoint rotation, corruption fallback, deterministic ties and generation limit\n";
}
