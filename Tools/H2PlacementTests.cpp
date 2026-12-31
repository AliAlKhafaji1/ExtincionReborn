#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingPlacement.h"
#include <cassert>
#include <limits>
#include <iostream>

using namespace ERBuildingLayout;
using S=EBuildStatus;
using P=EBuildPart;
using A=EBuildAction;
static FBuildRequest Request(P Part,FPoint3 Target,A Action=A::Place)
{ return {Part,Action,{0,0,160},Target}; }

int main()
{
    FOccupancy O;
    FOccupancySnapshot Preview;
    auto Foundation=Request(P::Foundation,{0,0,0});
    assert(PreviewPlacement(O,Foundation,Preview)==S::Success);
    assert(O.FoundationCount()==0 && Preview.Foundations.size()==1);
    assert(ApplyPlacement(O,Foundation)==S::Success);
    assert(ApplyPlacement(O,Foundation)==S::Occupied);
    assert(PreviewPlacement(O,Foundation,Preview)==S::Occupied && Preview.Foundations.size()==1);
    assert(ApplyPlacement(O,Request(P::Roof,{0,0,250}))==S::Unsupported);
    assert(ApplyPlacement(O,Request(P::DoorFrame,{0,-150,125}))==S::Success);
    assert(ApplyPlacement(O,Request(P::Wall,{150,0,125}))==S::Success);
    assert(ApplyPlacement(O,Request(P::WindowFrame,{0,-150,125}))==S::Occupied);
    assert(ApplyPlacement(O,Request(P::Roof,{0,0,250}))==S::Success);
    assert(ApplyPlacement(O,Request(P::Wall,{150,0,125},A::Remove))==S::WouldRemoveSupport);
    assert(ApplyPlacement(O,Request(P::Wall,{0,-150,125},A::Remove))==S::Missing);
    assert(ApplyPlacement(O,Request(P::Roof,{0,0,250},A::Remove))==S::Success);
    assert(ApplyPlacement(O,Request(P::DoorFrame,{0,-150,125},A::Remove))==S::Success);
    assert(ApplyPlacement(O,Request(P::Wall,{150,0,125},A::Remove))==S::Success);
    assert(ApplyPlacement(O,Request(P::Foundation,{0,0,0},A::Remove))==S::Success);

    FResolvedPlacement Out{{42,42},ESide::North,{1,2,3}};
    assert(ResolvePlacement(Request(P::Foundation,{100,100,0}),Out)==S::NoSnap && Out.Cell.X==42);
    assert(ResolvePlacement(Request(P::Foundation,{0,0,81}),Out)==S::NoSnap);
    assert(ResolvePlacement(Request(P::Foundation,{600,0,0}),Out)==S::OutOfReach);
    FBuildRequest Near{P::Foundation,A::Place,{540,0,0},{79,0,0}};
    assert(ResolvePlacement(Near,Out)==S::OutOfReach); // target reachable, anchor not
    Near.Source={520,0,0};
    assert(ResolvePlacement(Near,Out)==S::Success && Out.Cell.X==0);
    Near.Target.X=std::numeric_limits<double>::quiet_NaN();
    assert(ResolvePlacement(Near,Out)==S::Invalid);
    assert(!TryResolveEdge(Near.Target,Out));
    Near.Target={0,0,0}; Near.Part=static_cast<P>(255);
    assert(ResolvePlacement(Near,Out)==S::Invalid);

    // Every canonical edge midpoint, both sides and minimum-grid boundaries.
    int Cases=0;
    for(int X : {-MaxCell,-1,0,1,MaxCell})
        for(int Y : {-MaxCell,-1,0,1,MaxCell})
            for(ESide Side : {ESide::North,ESide::East,ESide::South,ESide::West})
            {
                FWallKey Expected, Actual;
                assert(TryWallKey({X,Y},Side,Expected));
                FPoint3 Target{X*CellSizeCm,Y*CellSizeCm,125};
                if(Side==ESide::North) Target.Y+=150;
                if(Side==ESide::South) Target.Y-=150;
                if(Side==ESide::East) Target.X+=150;
                if(Side==ESide::West) Target.X-=150;
                FBuildRequest B{P::Wall,A::Place,Target,Target};
                assert(ResolvePlacement(B,Out)==S::Success);
                assert(TryWallKey(Out.Cell,Out.Side,Actual) && Actual==Expected);
                FOccupancy Test;
                assert(Test.AddFoundation({X,Y})==EPlacementResult::Success);
                assert(ApplyPlacement(Test,B)==S::Success);
                assert(ApplyPlacement(Test,B)==S::Occupied);
                B.Action=A::Remove;
                assert(ApplyPlacement(Test,B)==S::Success);
                ++Cases;
            }
    // Assemble the complete roofed demo using only the new request API.
    FOccupancy House;
    auto BuildAt=[&](P Kind,FPoint3 Target)
    {
        const FBuildRequest B{Kind,A::Place,{150,150,160},Target};
        assert(ApplyPlacement(House,B)==S::Success);
    };
    for(int X=0;X<2;++X)
        for(int Y=0;Y<2;++Y) BuildAt(P::Foundation,{300.0*X,300.0*Y,0});
    for(int I=0;I<2;++I)
    {
        BuildAt(P::Wall,{300.0*I,450,125});
        BuildAt(I==0?P::DoorFrame:P::Wall,{300.0*I,-150,125});
        BuildAt(P::Wall,{-150,300.0*I,125});
        BuildAt(I==1?P::WindowFrame:P::Wall,{450,300.0*I,125});
    }
    for(int X=0;X<2;++X)
        for(int Y=0;Y<2;++Y) BuildAt(P::Roof,{300.0*X,300.0*Y,250});
    assert(House.FoundationCount()==4 && House.EdgeCount()==8 && House.RoofCount()==4);
    std::vector<FBox> Boxes;
    assert(TryBuildGeometry(House.Capture(),Boxes) && Boxes.size()==21);
    std::cout << "PASS: complete 6 x 6 m house assembled through 16 validated requests; 21 geometry boxes\n";
    std::cout << "PASS: isolated preview, revalidation, reach, invalid input, typed removal, roof support and "
              << Cases << " edge midpoint cases\n";
}
