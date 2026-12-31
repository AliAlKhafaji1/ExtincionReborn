#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUpperStorey.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto Base=MakeDemoHouse(true);
    FFurnishings Furniture;
    FUpperStorey Upper,Next;
    FBuildRequest R{EBuildPart::DoorFrame,EBuildAction::Place,{0,150,125},{0,150,125}};
    FBuildEvidence E;
    E.HasAnchor=true;E.Part=R.Part;E.Anchor=R.Target;E.Clearance=EClearance::Clear;
    assert(PrepareUpperBuild(Base,Furniture,Upper,R,20,E,Next).Status==ETransactionStatus::Success);
    Upper=Next;
    assert(Upper.ClosedDoors.empty());
    const auto Clear=[](const FBox& B){return B.Z==DoorHeightCm/2;};
    const auto Blocked=[](const FBox&){return false;};
    assert(!PrepareUpperDoorToggle(Base,Furniture,Upper,R,Blocked,Next));
    assert(Next.ClosedDoors.empty());
    assert(PrepareUpperDoorToggle(Base,Furniture,Upper,R,Clear,Next));
    Upper=Next;
    assert(Upper.ClosedDoors.size()==1);
    std::vector<FBox> Geometry;
    assert(TryUpperGeometry(Base,Furniture,Upper,Geometry));
    assert(Geometry.back().Z==UpperStoreyZ+DoorHeightCm/2);
    assert(Geometry.back().SizeY==DoorPanelThicknessCm);
    // Opening should not require clearance; failure on invalid target leaves output unchanged.
    assert(PrepareUpperDoorToggle(Base,Furniture,Upper,R,Blocked,Next));
    assert(Next.ClosedDoors.empty());
    auto Invalid=R;Invalid.Part=EBuildPart::GateFrame;
    assert(!PrepareUpperDoorToggle(Base,Furniture,Upper,Invalid,Clear,Next));
    assert(Next.ClosedDoors.empty());
    // An unrelated build preserves door state; removing the frame prunes it.
    FBuildRequest Wall{EBuildPart::Wall,EBuildAction::Place,{150,0,125},{150,0,125}};
    E.Part=Wall.Part;E.Anchor=Wall.Target;
    assert(PrepareUpperBuild(Base,Furniture,Upper,Wall,20,E,Next).Status==ETransactionStatus::Success);
    assert(Next.ClosedDoors==Upper.ClosedDoors);
    R.Action=EBuildAction::Remove;E.Part=R.Part;E.Anchor=R.Target;
    assert(PrepareUpperBuild(Base,Furniture,Next,R,20,E,Upper).Status==ETransactionStatus::Success);
    assert(Upper.ClosedDoors.empty());
    // Closed key without a matching upper door cannot be restored/rendered.
    Upper.ClosedDoors=Next.ClosedDoors;
    FOccupancy Check;
    assert(!TryMakeUpperLayout(Base,Furniture,Upper,Check));
    assert(!TryUpperGeometry(Base,Furniture,Upper,Geometry));
    std::cout<<"PASS: upper door clearance, independent state, offset geometry, reopening, pruning and invalid record rejection\n";
}
