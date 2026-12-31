#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingShelter.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto Base=MakeDemoHouse(true);
    FClosedDoors Doors;
    FFurnishings Furniture;
    Furniture.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Bed,{}});
    Furniture.emplace(FCell{1,1},FFurnitureRecord{EFurniture::Chest,{}});
    FUpperStorey Upper;
    std::vector<FShelterZone> Zones;
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones.size()==1);
    assert(Zones[0].Tiles.size()==4 && Zones[0].AreaSquareMeters()==36 && Zones[0].ExposedEdges==2);
    assert(Zones[0].Beds==1 && Zones[0].Chests==1 && !Zones[0].IsEnclosed());
    FWallKey South;assert(TryWallKey({0,0},ESide::South,South));
    Doors.insert(South);
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones[0].ExposedEdges==1);
    for(auto& E:Base.Edges) if(E.Part==EEdgePart::WindowFrame) E.Part=EEdgePart::Wall;
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones[0].IsEnclosed());
    FOccupancy Layout;assert(Layout.Restore(Base)==ERestoreResult::Success);
    assert(Layout.AddEdge({0,0},ESide::East,EEdgePart::DoorFrame)==EPlacementResult::Success);
    assert(Layout.AddEdge({0,1},ESide::East,EEdgePart::Wall)==EPlacementResult::Success);
    Base=Layout.Capture();
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones.size()==1);
    FWallKey Interior;assert(TryWallKey({0,0},ESide::East,Interior));Doors.insert(Interior);
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones.size()==2);
    assert(Zones[0].IsEnclosed() && Zones[1].IsEnclosed() && Zones[0].Tiles.size()==2 && Zones[1].Tiles.size()==2);
    assert(Zones[0].Beds==1 && Zones[1].Chests==1);
    // Opening the external door exposes only the connected left zone.
    Doors.erase(South);
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && !Zones[0].IsEnclosed() && Zones[1].IsEnclosed());
    // Upper closed enclosure on same grid coordinates is independent.
    auto UpperLayout=MakeDemoHouse(true);
    for(auto& E:UpperLayout.Edges) if(E.Part==EEdgePart::WindowFrame) E.Part=EEdgePart::Wall;
    Upper.Edges=UpperLayout.Edges;Upper.Roofs=UpperLayout.Roofs;Upper.ClosedDoors.insert(South);
    Upper.Furniture.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Bed,{}});
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones.size()==3);
    assert(Zones[2].Level==1 && Zones[2].IsEnclosed() && Zones[2].Beds==1 && Zones[2].AreaSquareMeters()==36);
    // Record ordering has no impact. Bad door or duplicate roof rejects without changing output.
    std::reverse(Base.Roofs.begin(),Base.Roofs.end());
    assert(TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones[0].Id==FCell({0,0}));
    Doors.insert({{99,99},EAxis::AlongX});
    assert(!TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones) && Zones.size()==3);
    std::cout<<"PASS: deterministic roofed zones, openings, closed partitions, exterior exposure, upper floors, furnishings and rejected corrupt state\n";
}
