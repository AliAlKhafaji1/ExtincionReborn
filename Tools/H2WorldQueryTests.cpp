#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingWorldQueries.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ERBuildingLayout;
using P=EBuildPart;
using A=EBuildAction;

static FBuildRequest At(P Kind,FPoint3 Target)
{ return {Kind,A::Place,{0,0,160},Target}; }
static bool Contains(const FBox& B,FPoint3 P)
{
    return std::abs(B.X-P.X)<B.SizeX/2 && std::abs(B.Y-P.Y)<B.SizeY/2 &&
           std::abs(B.Z-P.Z)<B.SizeZ/2;
}
static bool Contains(const FBuildQueryPlan& Plan,FPoint3 P)
{
    for(const auto& Box:Plan.ClearanceBoxes) if(Contains(Box,P)) return true;
    return false;
}

int main()
{
    FBuildQueryPlan Query;
    assert(TryMakeWorldQueryPlan(At(P::Foundation,{0,0,0}),Query));
    assert(Query.GroundTraces.size()==9 && Query.ClearanceBoxes.size()==1);
    assert(Query.GroundTraces[0].Start.X==-140 && Query.GroundTraces[0].Start.Y==-140);
    assert(Query.GroundTraces[4].Start.Z==30 && Query.GroundTraces[4].End.Z==-90);
    assert(Query.GroundTraces[8].End.X==140 && Query.GroundTraces[8].End.Y==140);
    const auto B=Query.ClearanceBoxes[0];
    assert(B.SizeX==298 && B.SizeY==298 && B.SizeZ==13 && B.Z==-7.5);
    assert(!Contains(Query,{0,0,-15}) && Contains(Query,{0,0,-7}) && !Contains(Query,{0,0,0}));

    assert(TryMakeWorldQueryPlan(At(P::DoorFrame,{0,-150,125}),Query));
    assert(Query.GroundTraces.empty() && Query.ClearanceBoxes.size()==3);
    assert(!Contains(Query,{0,-150,100}) && Contains(Query,{75,-150,100}) && Contains(Query,{0,-150,230}));
    assert(TryMakeWorldQueryPlan(At(P::WindowFrame,{150,0,125}),Query));
    assert(Query.ClearanceBoxes.size()==4 && Query.GroundTraces.empty());
    assert(!Contains(Query,{150,0,140}) && Contains(Query,{150,0,40}) && Contains(Query,{150,0,220}));
    assert(TryMakeWorldQueryPlan(At(P::Roof,{0,0,250}),Query));
    assert(Query.ClearanceBoxes.size()==1 && Query.ClearanceBoxes[0].Z==260 && Query.ClearanceBoxes[0].SizeZ==18);
    auto Invalid=At(P::Roof,{0,0,250}); Invalid.Action=A::Remove;
    assert(!TryMakeWorldQueryPlan(Invalid,Query) && Query.ClearanceBoxes[0].Z==260);
    Invalid.Action=A::Place; Invalid.Target.Z=std::numeric_limits<double>::quiet_NaN();
    assert(!TryMakeWorldQueryPlan(Invalid,Query) && Query.ClearanceBoxes[0].Z==260);

    int Cases=0;
    for(int X : {-MaxCell,0,MaxCell})
        for(int Y : {-MaxCell,0,MaxCell})
            for(ESide Side : {ESide::North,ESide::East,ESide::South,ESide::West})
            {
                FPoint3 Target{X*CellSizeCm,Y*CellSizeCm,125};
                if(Side==ESide::North) Target.Y+=150;
                if(Side==ESide::South) Target.Y-=150;
                if(Side==ESide::East) Target.X+=150;
                if(Side==ESide::West) Target.X-=150;
                assert(TryMakeWorldQueryPlan({P::Wall,A::Place,Target,Target},Query));
                assert(Query.ClearanceBoxes.size()==1 && Contains(Query,Target));
                const auto& Box=Query.ClearanceBoxes[0];
                assert(Box.X==Target.X && Box.Y==Target.Y && Box.Z==125 && Box.SizeZ==248);
                ++Cases;
            }
    std::cout << "PASS: nine ground traces, contact-band clearance, door/window openings, roof, failed-plan preservation and " << Cases << " wall query cases\n";
}
