#include "ERH2TestSave.h"

bool UERH2TestSave::Encode(const ERBuildingLayout::FOccupancySnapshot& Snapshot)
{
    using namespace ERBuildingLayout;
    std::vector<FBuildRequest> Requests;
    if(!TryMakeRestoreRequests(Snapshot,Requests)) return false;
    FOccupancy Validated;
    if(Validated.Restore(Snapshot)!=ERestoreResult::Success) return false;
    const auto C=Validated.Capture();
    Version=static_cast<int32>(C.Version);
    Foundations.Reset();Edges.Reset();Roofs.Reset();
    for(auto Cell:C.Foundations) Foundations.Add(FIntPoint(Cell.X,Cell.Y));
    for(auto Cell:C.Roofs) Roofs.Add(FIntPoint(Cell.X,Cell.Y));
    for(const auto& Edge:C.Edges)
    {
        FERH2SavedEdge R;
        R.Cell=FIntPoint(Edge.Key.Cell.X,Edge.Key.Cell.Y);
        R.Axis=static_cast<uint8>(Edge.Key.Axis);
        R.Part=static_cast<uint8>(Edge.Part);
        Edges.Add(R);
    }
    return true;
}

bool UERH2TestSave::Decode(ERBuildingLayout::FOccupancySnapshot& Out) const
{
    using namespace ERBuildingLayout;
    if(Version!=1 && Version!=static_cast<int32>(FOccupancySnapshot::CurrentVersion)) return false;
    const int64 Count=static_cast<int64>(Foundations.Num())+Edges.Num()+Roofs.Num();
    if(Count>static_cast<int64>(MaxIsolatedSavePieces)) return false;
    FOccupancySnapshot Candidate;
    Candidate.Version=static_cast<uint32>(Version);
    for(const auto& Cell:Foundations) Candidate.Foundations.push_back({Cell.X,Cell.Y});
    for(const auto& Cell:Roofs) Candidate.Roofs.push_back({Cell.X,Cell.Y});
    for(const auto& Edge:Edges)
        Candidate.Edges.push_back({{{Edge.Cell.X,Edge.Cell.Y},static_cast<ERBuildingLayout::EAxis>(Edge.Axis)},
            static_cast<EEdgePart>(Edge.Part)});
    FOccupancy Validated;
    if(Validated.Restore(Candidate)!=ERestoreResult::Success) return false;
    Out=Validated.Capture();
    return true;
}
