#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingOccupancy.h"
#include <cassert>
#include <iostream>

using namespace ERBuildingLayout;
using R=EPlacementResult;
using P=EEdgePart;

int main()
{
    FOccupancy O;
    assert(O.AddEdge({0,0},ESide::North,P::Wall)==R::Unsupported);
    assert(O.AddFoundation({MaxCell+1,0})==R::Invalid);
    assert(O.AddFoundation({0,0})==R::Success);
    assert(O.AddFoundation({0,0})==R::Occupied);
    assert(O.AddFoundation({1,0})==R::Success);
    assert(O.AddEdge({0,0},ESide::East,P::DoorFrame)==R::Success);
    assert(O.AddEdge({1,0},ESide::West,P::WindowFrame)==R::Occupied);
    P Part=P::Wall;
    assert(O.TryGetEdge({1,0},ESide::West,Part) && Part==P::DoorFrame);
    assert(O.RemoveFoundation({0,0})==R::Success);
    assert(O.RemoveFoundation({1,0})==R::WouldRemoveSupport);
    assert(O.FoundationCount()==1 && O.EdgeCount()==1);
    assert(O.TryGetEdge({0,0},ESide::East,Part) && Part==P::DoorFrame);
    assert(O.RemoveEdge({1,0},ESide::West)==R::Success);
    assert(O.RemoveEdge({1,0},ESide::West)==R::Missing);
    assert(!O.TryGetEdge({0,0},ESide::East,Part) && Part==P::DoorFrame);
    assert(O.RemoveFoundation({1,0})==R::Success);
    assert(O.RemoveFoundation({1,0})==R::Missing);
    assert(O.FoundationCount()==0 && O.EdgeCount()==0);
    assert(O.AddFoundation({-MaxCell,0})==R::Success);
    assert(O.AddEdge({-MaxCell,0},ESide::West,P::WindowFrame)==R::Success);
    assert(O.RemoveFoundation({-MaxCell,0})==R::WouldRemoveSupport);
    assert(O.AddEdge({-MaxCell,0},ESide::North,static_cast<P>(99))==R::Invalid);
    assert(O.AddEdge({-MaxCell,0},static_cast<ESide>(99),P::Wall)==R::Invalid);
    assert(O.RemoveEdge({-MaxCell,0},ESide::West)==R::Success);
    assert(O.RemoveFoundation({-MaxCell,0})==R::Success);

    // Independent 2 x 2 house layout: 8 exterior edge slots, no duplicates.
    FOccupancy House;
    for(int X=0;X<2;++X)
        for(int Y=0;Y<2;++Y)
            assert(House.AddFoundation({X,Y})==R::Success);
    for(int I=0;I<2;++I)
    {
        assert(House.AddEdge({I,1},ESide::North,P::Wall)==R::Success);
        assert(House.AddEdge({I,0},ESide::South,I==0?P::DoorFrame:P::Wall)==R::Success);
        assert(House.AddEdge({0,I},ESide::West,P::Wall)==R::Success);
        assert(House.AddEdge({1,I},ESide::East,I==1?P::WindowFrame:P::Wall)==R::Success);
    }
    assert(House.FoundationCount()==4 && House.EdgeCount()==8);
    assert(House.RemoveFoundation({0,0})==R::WouldRemoveSupport);
    std::cout << "PASS: duplicate, unsupported, removal, invalid and boundary cases\n"
              << "PASS: 6 x 6 m test house; 4 foundations, 6 walls, 1 door frame, 1 window frame\n";

    // Verify opposite-side behavior and support removal at many cells.
    int Cases=0;
    for(int X=-15;X<=15;++X)
        for(int Y=-15;Y<=15;++Y)
        {
            const ESide Sides[]={ESide::North,ESide::East,ESide::South,ESide::West};
            for(int D=0;D<4;++D)
            {
                FOccupancy T;
                FCell A{X,Y}, B;
                assert(TryAdjacent(A,Sides[D],B));
                assert(T.AddFoundation(A)==R::Success);
                assert(T.AddFoundation(B)==R::Success);
                assert(T.AddEdge(A,Sides[D],P::Wall)==R::Success);
                assert(T.AddEdge(B,Sides[(D+2)%4],P::DoorFrame)==R::Occupied);
                assert(T.RemoveFoundation(A)==R::Success);
                assert(T.RemoveFoundation(B)==R::WouldRemoveSupport);
                assert(T.RemoveEdge(B,Sides[(D+2)%4])==R::Success);
                assert(T.RemoveFoundation(B)==R::Success);
                assert(T.FoundationCount()==0 && T.EdgeCount()==0);
                ++Cases;
            }
        }
    std::cout << "PASS: " << Cases << " shared-occupancy and support-removal scenarios\n";
}
