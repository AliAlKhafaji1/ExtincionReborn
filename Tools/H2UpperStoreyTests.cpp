#include "../ExtinctionReborn/Source/ExtinctionReborn/ERBuildingUpperStorey.h"
#include <cassert>
#include <iostream>
using namespace ERBuildingLayout;
int main()
{
    auto Base=MakeDemoHouse(true);
    FUpperStorey Upper,Next;
    FFurnishings Furniture;
    FBuildRequest R{EBuildPart::Wall,EBuildAction::Place,{0,150,125},{0,150,125}};
    FBuildEvidence E;
    E.HasAnchor=true;E.Part=R.Part;E.Anchor=R.Target;E.Clearance=EClearance::Clear;
    assert(PrepareUpperBuild(MakeDemoHouse(false),Furniture,Upper,R,20,E,Next).Status!=ETransactionStatus::Success);
    assert(PrepareUpperBuild(Base,Furniture,Upper,R,4,E,Next).Status==ETransactionStatus::InsufficientWood);
    int Debit=0,Discard=0,Publish=0;
    auto Stage=[](const FUpperStorey&){return true;};
    assert(CommitUpperBuild(Base,Furniture,Upper,R,20,E,[](const FUpperStorey&){return false;},[&](){++Discard;},[&](int N){Debit+=N;return true;},[&](){++Publish;}).Status==ETransactionStatus::WorldStageRejected);
    assert(Upper.Count()==0 && Debit==0 && Discard==1 && Publish==0);
    assert(CommitUpperBuild(Base,Furniture,Upper,R,20,E,Stage,[&](){++Discard;},[&](int N){Debit+=N;return true;},[&](){++Publish;}).Status==ETransactionStatus::Success);
    assert(Upper.Count()==1 && Debit==5 && Publish==1);
    R.Target=R.Source={150,0,125};E.Anchor=R.Target;
    assert(PrepareUpperBuild(Base,Furniture,Upper,R,20,E,Next).Status==ETransactionStatus::Success);Upper=Next;
    FBuildRequest Roof{EBuildPart::Roof,EBuildAction::Place,{0,0,250},{0,0,250}};
    E.Part=Roof.Part;E.Anchor=Roof.Target;
    assert(PrepareUpperBuild(Base,Furniture,Upper,Roof,20,E,Next).Status==ETransactionStatus::Success);Upper=Next;
    std::vector<FBox> Boxes;
    assert(TryUpperGeometry(Base,Furniture,Upper,Boxes) && Boxes.size()==3);
    assert(Boxes[0].Z>=UpperStoreyZ && Boxes.back().Z==UpperStoreyZ+WallHeightCm+RoofDepthCm/2);
    FOccupancy BaseLayout;
    assert(BaseLayout.Restore(Base)==ERestoreResult::Success);
    assert(BaseLayout.RemoveRoof({0,0})==EPlacementResult::Success);
    FOccupancy Check;
    assert(!TryMakeUpperLayout(BaseLayout.Capture(),Furniture,Upper,Check));
    // Stair from adjacent uncovered foundation protects its upper landing entrance.
    assert(BaseLayout.Restore(Base)==ERestoreResult::Success);
    assert(BaseLayout.AddFoundation({-1,0})==EPlacementResult::Success);
    Furniture.emplace(FCell{-1,0},FFurnitureRecord{EFurniture::StairEast,{}});
    assert(TryMakeUpperLayout(BaseLayout.Capture(),Furniture,Upper,Check));
    R.Target=R.Source={-150,0,125}; E.Part=R.Part; E.Anchor=R.Target;
    assert(PrepareUpperBuild(BaseLayout.Capture(),Furniture,Upper,R,20,E,Next).Status==ETransactionStatus::WorldStageRejected);
    assert(Upper.Count()==3);
    std::cout<<"PASS: supported upper levels, geometry offset, staged costs, roof removal protection and stair landing clearance\n";
}
