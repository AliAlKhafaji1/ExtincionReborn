#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingLayout.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ERBuildingLayout;

int main()
{
    const FPoint Origin{1000.0, -2500.0};
    FCell Cell{77, 88};
    assert(TrySnap(Origin, {1300.0, -2800.0}, Cell) && (Cell == FCell{1,-1}));
    assert(TrySnap(Origin, {1380.0, -2800.0}, Cell));
    assert(!TrySnap(Origin, {1380.01, -2800.0}, Cell) && (Cell == FCell{1,-1}));
    assert(!TrySnap(Origin, {1360.0, -2740.0}, Cell));
    assert(!TrySnap(Origin, {std::numeric_limits<double>::quiet_NaN(), 0.0}, Cell));
    assert(!TrySnap(Origin, {std::numeric_limits<double>::infinity(), 0.0}, Cell));
    assert(!TrySnap({-std::numeric_limits<double>::max(), 0.0}, {std::numeric_limits<double>::max(), 0.0}, Cell));
    assert(!TrySnap(Origin, {Origin.X + (MaxCell + 1.0)*CellSizeCm, Origin.Y}, Cell));
    assert(TrySnap(Origin, {Origin.X - MaxCell*CellSizeCm, Origin.Y}, Cell));
    assert((Cell == FCell{-MaxCell,0}));
    FPoint Center{4.0,5.0};
    assert(!TryCenter(Origin, {MaxCell+1, 0}, Center) && Center.X==4.0 && Center.Y==5.0);
    FCell Next{9,9};
    assert(!TryAdjacent({MaxCell,0}, ESide::East, Next) && (Next==FCell{9,9}));
    assert(!TryAdjacent({0,0}, static_cast<ESide>(99), Next));
    auto Has = [](FCell C) { return C == FCell{0,0}; };
    assert(IsWallSupported({0,0}, ESide::North, Has));
    assert(IsWallSupported({0,1}, ESide::South, Has));
    assert(!IsWallSupported({0,2}, ESide::South, Has));
    assert(!IsWallSupported({0,0}, static_cast<ESide>(99), Has));
    int Count=0;
    for (int X=-30; X<=30; ++X)
        for (int Y=-30; Y<=30; ++Y)
        {
            FCell C{X,Y};
            FPoint P;
            assert(TryCenter(Origin,C,P));
            assert(TrySnap(Origin,P,Cell) && Cell==C);
            const ESide Sides[]={ESide::North, ESide::East, ESide::South, ESide::West};
            for (int D=0; D<4; ++D)
            {
                FWallKey A,B;
                assert(TryAdjacent(C,Sides[D],Next));
                assert(TryWallKey(C,Sides[D],A));
                assert(TryWallKey(Next,Sides[(D+2)%4],B));
                assert(A==B);
                ++Count;
            }
        }
    FWallKey Boundary;
    assert(TryWallKey({-MaxCell,0},ESide::West,Boundary));
    assert(Boundary.Cell.X == -MaxCell-1);
    std::cout << "PASS: " << Count << " shared-edge cases plus snapping, boundaries and support tests\n";
}
