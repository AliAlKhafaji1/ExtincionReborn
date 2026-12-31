#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingOccupancy.h"
#include <algorithm>
#include <cassert>
#include <iostream>

using namespace ERBuildingLayout;
using R = EPlacementResult;
using P = EEdgePart;
using S = ERestoreResult;

static bool Equal(const FOccupancySnapshot& A, const FOccupancySnapshot& B)
{
    if (A.Version != B.Version || A.Foundations != B.Foundations || A.Roofs != B.Roofs ||
        A.Edges.size() != B.Edges.size()) return false;
    for (std::size_t I = 0; I < A.Edges.size(); ++I)
        if (!(A.Edges[I].Key == B.Edges[I].Key) || A.Edges[I].Part != B.Edges[I].Part) return false;
    return true;
}

int main()
{
    FOccupancy House;
    for (int X=0; X<2; ++X)
        for (int Y=0; Y<2; ++Y)
            assert(House.AddFoundation({X,Y}) == R::Success);
    for (int I=0; I<2; ++I)
    {
        assert(House.AddEdge({I,1},ESide::North,P::Wall)==R::Success);
        assert(House.AddEdge({I,0},ESide::South,I==0?P::DoorFrame:P::Wall)==R::Success);
        assert(House.AddEdge({0,I},ESide::West,P::Wall)==R::Success);
        assert(House.AddEdge({1,I},ESide::East,I==1?P::WindowFrame:P::Wall)==R::Success);
    }
    const auto Original = House.Capture();
    FOccupancy Restored;
    assert(Restored.AddFoundation({9,9}) == R::Success);
    assert(Restored.Restore(Original) == S::Success);
    assert(Equal(Original, Restored.Capture()));
    assert(!Restored.HasFoundation({9,9}));
    auto Shuffled = Original;
    std::reverse(Shuffled.Foundations.begin(), Shuffled.Foundations.end());
    std::reverse(Shuffled.Edges.begin(), Shuffled.Edges.end());
    assert(Restored.Restore(Shuffled) == S::Success);
    assert(Equal(Original, Restored.Capture()));

    auto Reject = [&](FOccupancySnapshot Bad, S Expected)
    {
        assert(Restored.Restore(Bad) == Expected);
        assert(Equal(Original, Restored.Capture()));
    };
    auto Bad=Original; ++Bad.Version; Reject(Bad,S::UnsupportedVersion);
    Bad=Original; Bad.Foundations.push_back(Bad.Foundations.front()); Reject(Bad,S::InvalidFoundation);
    Bad=Original; Bad.Foundations.push_back({MaxCell+1,0}); Reject(Bad,S::InvalidFoundation);
    Bad=Original; Bad.Edges.push_back(Bad.Edges.front()); Reject(Bad,S::InvalidEdge);
    Bad=Original; Bad.Edges[0].Part=static_cast<P>(255); Reject(Bad,S::InvalidEdge);
    Bad=Original; Bad.Edges[0].Key.Axis=static_cast<EAxis>(255); Reject(Bad,S::InvalidEdge);
    Bad=Original; Bad.Foundations.clear(); Reject(Bad,S::InvalidEdge);
    Bad=Original; Bad.Edges[0].Key.Cell={MaxCell+1,0}; Reject(Bad,S::InvalidEdge);
    Bad=Original; Bad.Edges[0].Key.Cell={-MaxCell-2,0}; Reject(Bad,S::InvalidEdge);

    // Check roundtrip for every outer edge including minimum-cell canonical keys.
    FOccupancy Boundary;
    for (int X : {-MaxCell,MaxCell})
        for (int Y : {-MaxCell,MaxCell})
        {
            assert(Boundary.AddFoundation({X,Y})==R::Success);
            for (ESide Side : {ESide::North,ESide::East,ESide::South,ESide::West})
                assert(Boundary.AddEdge({X,Y},Side,P::Wall)==R::Success);
        }
    assert(Restored.Restore(Boundary.Capture())==S::Success);
    assert(Equal(Boundary.Capture(),Restored.Capture()));
    assert(Restored.Restore(FOccupancySnapshot{})==S::Success);
    assert(Restored.FoundationCount()==0 && Restored.EdgeCount()==0);
    std::cout << "PASS: house roundtrip, deterministic ordering, replacement, nine invalid snapshots, 16 boundary edges and empty restore\n";
}
