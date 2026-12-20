#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingGeometry.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>

using namespace ERBuildingLayout;
using R = EPlacementResult;
using P = EEdgePart;

static bool Contains(const FBox& B, double X, double Y, double Z)
{
    return std::abs(X-B.X) < B.SizeX/2 && std::abs(Y-B.Y) < B.SizeY/2 && std::abs(Z-B.Z) < B.SizeZ/2;
}
static bool Inside(const std::vector<FBox>& B, double X, double Y, double Z)
{
    return std::any_of(B.begin(), B.end(), [&](const FBox& Box){ return Contains(Box,X,Y,Z); });
}

// Optional OBJ export of the exact tested boxes (Z up, centimeters, original geometry).
static bool ExportObj(const char* Path, const std::vector<FBox>& Boxes)
{
    std::ofstream Out(Path);
    if (!Out) return false;
    int Start = 1;
    for (const FBox& B : Boxes)
    {
        Out << "o Box_" << Start << '\n';
        for (int Z : {-1,1})
            for (int Y : {-1,1})
                for (int X : {-1,1})
                    Out << "v " << B.X+X*B.SizeX/2 << ' ' << B.Y+Y*B.SizeY/2 << ' ' << B.Z+Z*B.SizeZ/2 << '\n';
        const int F[][4] = {{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};
        for (const auto& Face : F)
            Out << "f " << Start+Face[0] << ' ' << Start+Face[1] << ' ' << Start+Face[2] << ' ' << Start+Face[3] << '\n';
        Start += 8;
    }
    return static_cast<bool>(Out);
}

int main(int argc, char** argv)
{
    const auto House=MakeDemoHouse();
    std::vector<FBox> B;
    assert(House.Foundations.size()==4 && House.Edges.size()==8);
    assert(TryBuildGeometry(House,B) && B.size()==17);
    // Door faces south (x=0, y=-150); 100x210 opening remains empty.
    assert(!Inside(B,0,-150,100) && Inside(B,0,-150,230) && Inside(B,75,-150,100));
    // Window faces east (x=450,y=300); 120x100 opening at z=90.
    assert(!Inside(B,450,300,140) && Inside(B,450,300,50) && Inside(B,450,300,220));
    assert(Inside(B,450,390,140));
    assert(Inside(B,0,0,-15) && !Inside(B,0,0,30));
    for (const auto& Box : B)
        assert(Box.SizeX>0 && Box.SizeY>0 && Box.SizeZ>0);

    const auto DemoBoxes=B;
    auto Invalid=House; Invalid.Foundations.clear();
    assert(!TryBuildGeometry(Invalid,B) && B.size()==17 && Inside(B,0,-150,230));

    // Verify orientation and exact edge centers for every face and map boundary.
    int Cases=0;
    for(int X : {-MaxCell,-1,0,1,MaxCell})
        for(int Y : {-MaxCell,-1,0,1,MaxCell})
            for(ESide Side : {ESide::North,ESide::East,ESide::South,ESide::West})
            {
                FOccupancy O; assert(O.AddFoundation({X,Y})==R::Success);
                assert(O.AddEdge({X,Y},Side,P::Wall)==R::Success);
                assert(TryBuildGeometry(O.Capture(),B) && B.size()==2);
                const auto& W=B[1];
                const bool Horizontal=Side==ESide::North || Side==ESide::South;
                const double WX=X*CellSizeCm+(Side==ESide::East?150:Side==ESide::West?-150:0);
                const double WY=Y*CellSizeCm+(Side==ESide::North?150:Side==ESide::South?-150:0);
                assert(W.X==WX && W.Y==WY && W.Z==125);
                assert(W.SizeX==(Horizontal?300:15) && W.SizeY==(Horizontal?15:300));
                ++Cases;
            }
    assert(TryBuildGeometry(FOccupancySnapshot{},B) && B.empty());
    if(argc==2 && !ExportObj(argv[1],DemoBoxes)) return 1;
    if(argc==3)
    {
        if (!TryBuildGeometry(MakeDemoHouse(true),B) || B.size()!=21 || !ExportObj(argv[2],B)) return 1;
    }
    std::cout << "PASS: exact 6 x 6 m geometry, 17 boxes, clear door/window openings, invalid snapshot, "
              << Cases << " orientation/boundary cases, empty geometry\n";
}
