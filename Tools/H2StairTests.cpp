#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingFurnishings.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    for(auto Kind:{EFurniture::StairNorth,EFurniture::StairEast,EFurniture::StairSouth,EFurniture::StairWest})
    {
        FOccupancy Layout;
        const FCell Base{0,0};
        FCell Landing;assert(TryAdjacent(Base,StairSide(Kind),Landing));
        assert(Layout.AddFoundation(Base)==EPlacementResult::Success);
        assert(Layout.AddFoundation(Landing)==EPlacementResult::Success);
        FFurnishings Empty,Stairs;
        const FFurnishRequest R{Kind,EBuildAction::Place,{0,0,45},{0,0,45}};
        assert(PrepareFurnish(Layout.Capture(),Empty,R,100,[](FBox){return true;},Stairs).Status==EFurnishStatus::Unsupported);
        assert(Layout.AddEdge(Landing,ESide::East,EEdgePart::Wall)==EPlacementResult::Success);
        assert(Layout.AddEdge(Landing,ESide::West,EEdgePart::Wall)==EPlacementResult::Success);
        assert(Layout.AddRoof(Landing)==EPlacementResult::Success);
        assert(PrepareFurnish(Layout.Capture(),Empty,R,17,[](FBox){return true;},Stairs).Status==EFurnishStatus::InsufficientWood);
        assert(PrepareFurnish(Layout.Capture(),Empty,R,18,[](FBox){return true;},Stairs).Status==EFurnishStatus::Success);
        assert(ValidateFurnishings(Layout.Capture(),Stairs) && Stairs.size()==1);
        std::vector<FBox> Boxes;
        assert(TryFurnitureGeometry(Base,Kind,Boxes) && Boxes.size()==15);
        for(std::size_t I=0;I<Boxes.size();++I)
        {
            assert(Boxes[I].SizeZ==(I+1)*18 && Boxes[I].Z==Boxes[I].SizeZ/2);
            assert(std::abs(Boxes[I].X)+Boxes[I].SizeX/2<=150);
            assert(std::abs(Boxes[I].Y)+Boxes[I].SizeY/2<=150);
        }
        assert(Boxes.back().Z+Boxes.back().SizeZ/2==WallHeightCm+RoofDepthCm);
        assert(Layout.RemoveRoof(Landing)==EPlacementResult::Success);
        assert(!ValidateFurnishings(Layout.Capture(),Stairs));
    }
    std::cout<<"PASS: four stair orientations, landing support, exact 270cm rise, bounds, resource and support protection\n";
}
