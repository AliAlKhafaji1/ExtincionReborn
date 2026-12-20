#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingGeometry.h"
#include <cassert>
#include <iostream>

using namespace ERBuildingLayout;
using R = EPlacementResult;
using S = ERestoreResult;
using P = EEdgePart;

int main()
{
    const ESide Sides[]={ESide::North,ESide::East,ESide::South,ESide::West};
    int Cases=0;
    for (FCell Cell : {FCell{0,0}, FCell{-MaxCell,-MaxCell}, FCell{MaxCell,MaxCell}})
        for (int Mask=0; Mask<16; ++Mask)
        {
            FOccupancy O;
            assert(O.AddRoof(Cell)==R::Unsupported);
            assert(O.AddFoundation(Cell)==R::Success);
            int Count=0;
            for (int I=0; I<4; ++I)
                if (Mask & (1<<I))
                {
                    assert(O.AddEdge(Cell,Sides[I],I==0?P::DoorFrame:I==1?P::WindowFrame:P::Wall)==R::Success);
                    ++Count;
                }
            assert(O.RoofSupportCount(Cell)==static_cast<std::size_t>(Count));
            assert(O.AddRoof(Cell)==(Count>=2?R::Success:R::Unsupported));
            if (Count>=2)
            {
                assert(O.AddRoof(Cell)==R::Occupied);
                assert(O.RemoveFoundation(Cell)==R::WouldRemoveSupport);
                for (int I=0; I<4; ++I)
                    if (Mask & (1<<I))
                    {
                        FOccupancy Copy;
                        assert(Copy.Restore(O.Capture())==S::Success);
                        assert(Copy.RemoveEdge(Cell,Sides[I])==(Count==2?R::WouldRemoveSupport:R::Success));
                        assert(Copy.HasRoof(Cell));
                    }
                assert(O.RemoveRoof(Cell)==R::Success);
                assert(O.RemoveRoof(Cell)==R::Missing);
                for (int I=0; I<4; ++I)
                    if (Mask & (1<<I)) assert(O.RemoveEdge(Cell,Sides[I])==R::Success);
                assert(O.RemoveFoundation(Cell)==R::Success);
            }
            ++Cases;
        }

    // Shared edge supports neighboring roof tiles; removal via either side is guarded.
    FOccupancy Shared;
    assert(Shared.AddFoundation({0,0})==R::Success);
    assert(Shared.AddFoundation({1,0})==R::Success);
    assert(Shared.AddEdge({0,0},ESide::East,P::Wall)==R::Success);
    assert(Shared.AddEdge({0,0},ESide::North,P::Wall)==R::Success);
    assert(Shared.AddEdge({1,0},ESide::North,P::Wall)==R::Success);
    assert(Shared.AddRoof({0,0})==R::Success);
    assert(Shared.AddRoof({1,0})==R::Success);
    assert(Shared.RemoveEdge({0,0},ESide::East)==R::WouldRemoveSupport);
    assert(Shared.RemoveRoof({0,0})==R::Success);
    assert(Shared.RemoveEdge({0,0},ESide::East)==R::WouldRemoveSupport);
    assert(Shared.RemoveEdge({1,0},ESide::West)==R::WouldRemoveSupport);
    assert(Shared.RemoveRoof({1,0})==R::Success);
    assert(Shared.RemoveEdge({1,0},ESide::West)==R::Success);

    const auto House=MakeDemoHouse(true);
    assert(House.Roofs.size()==4 && House.Version==FOccupancySnapshot::CurrentVersion);
    FOccupancy Loaded;
    assert(Loaded.Restore(House)==S::Success && Loaded.RoofCount()==4);
    auto Bad=House;
    Bad.Roofs.push_back(Bad.Roofs[0]);
    assert(Loaded.Restore(Bad)==S::InvalidRoof && Loaded.RoofCount()==4);
    Bad=House; Bad.Roofs.push_back({MaxCell+1,0});
    assert(Loaded.Restore(Bad)==S::InvalidRoof && Loaded.RoofCount()==4);
    Bad=House; Bad.Edges.clear();
    assert(Loaded.Restore(Bad)==S::InvalidRoof && Loaded.RoofCount()==4 && Loaded.EdgeCount()==8);
    Bad=House; Bad.Version=1;
    assert(Loaded.Restore(Bad)==S::InvalidRoof && Loaded.RoofCount()==4);
    auto Old=MakeDemoHouse(false); Old.Version=1;
    assert(Loaded.Restore(Old)==S::Success && Loaded.RoofCount()==0 && Loaded.Capture().Version==FOccupancySnapshot::CurrentVersion);
    assert(Loaded.Restore(House)==S::Success && Loaded.RoofCount()==4);

    std::vector<FBox> Boxes;
    assert(TryBuildGeometry(House,Boxes) && Boxes.size()==21);
    for (std::size_t I=17; I<21; ++I)
    {
        const auto& B=Boxes[I];
        assert(B.Z==260 && B.SizeZ==20 && B.SizeX==300 && B.SizeY==300);
        assert(B.X==House.Roofs[I-17].X*300 && B.Y==House.Roofs[I-17].Y*300);
    }
    std::cout << "PASS: " << Cases << " support masks, shared wall protection, v1 migration, bad roof rollback and 4 geometry tiles\n";
}
