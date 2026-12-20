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
    Foundations.Reset();Edges.Reset();Roofs.Reset();ClosedDoorRecords.Reset();UpgradeRecords.Reset();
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
    if(Version!=1 && Version!=2 && Version!=static_cast<int32>(FOccupancySnapshot::CurrentVersion)) return false;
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

bool UERH2TestSave::EncodeDoors(const ERBuildingLayout::FOccupancySnapshot& Snapshot,const ERBuildingLayout::FClosedDoors& Doors)
{
    std::vector<ERBuildingLayout::FBox> Panels;
    if(Doors.size()>ERBuildingLayout::MaxIsolatedSavePieces || !ERBuildingLayout::TryDoorGeometry(Snapshot,Doors,Panels)) return false;
    ClosedDoorRecords.Reset();
    for(const auto& Key:Doors)
    {
        FERH2SavedEdge R;
        R.Cell=FIntPoint(Key.Cell.X,Key.Cell.Y);
        R.Axis=static_cast<uint8>(Key.Axis);
        ERBuildingLayout::FBox Box;
        ERBuildingLayout::EEdgePart Part;
        if(!ERBuildingLayout::TryDoorPanel(Snapshot,Key,Box,&Part)) return false;
        R.Part=static_cast<uint8>(Part);
        ClosedDoorRecords.Add(R);
    }
    return true;
}

bool UERH2TestSave::DecodeDoors(const ERBuildingLayout::FOccupancySnapshot& Snapshot,ERBuildingLayout::FClosedDoors& Out) const
{
    using namespace ERBuildingLayout;
    if(ClosedDoorRecords.Num()>static_cast<int32>(MaxIsolatedSavePieces)) return false;
    FClosedDoors Candidate;
    for(const auto& R:ClosedDoorRecords)
    {
        const FWallKey Key{{R.Cell.X,R.Cell.Y},static_cast<ERBuildingLayout::EAxis>(R.Axis)};
        ERBuildingLayout::FBox Box; EEdgePart Part;
        if(!TryDoorPanel(Snapshot,Key,Box,&Part) || R.Part!=static_cast<uint8>(Part) ||
            !Candidate.insert(Key).second) return false;
    }
    std::vector<ERBuildingLayout::FBox> Panels;
    if(!TryDoorGeometry(Snapshot,Candidate,Panels)) return false;
    Out.swap(Candidate);
    return true;
}

bool UERH2TestSave::EncodeUpgrades(const ERBuildingLayout::FOccupancySnapshot& Snapshot,const ERBuildingLayout::FUpgradeState& Upgrades)
{
    using namespace ERBuildingLayout;
    if(Upgrades.size()>MaxIsolatedSavePieces || !ValidateUpgrades(Snapshot,Upgrades)) return false;
    UpgradeRecords.Reset();
    for(const auto& Entry:Upgrades)
    {
        FERH2SavedUpgrade R;
        R.Cell=FIntPoint(Entry.first.Cell.X,Entry.first.Cell.Y);
        R.Axis=static_cast<uint8>(Entry.first.Axis);
        R.Part=static_cast<uint8>(Entry.first.Part);
        R.Tier=static_cast<uint8>(Entry.second);
        UpgradeRecords.Add(R);
    }
    return true;
}

bool UERH2TestSave::DecodeUpgrades(const ERBuildingLayout::FOccupancySnapshot& Snapshot,ERBuildingLayout::FUpgradeState& Out) const
{
    using namespace ERBuildingLayout;
    if(UpgradeRecords.Num()>static_cast<int32>(MaxIsolatedSavePieces)) return false;
    FUpgradeState Candidate;
    for(const auto& R:UpgradeRecords)
    {
        const FPieceKey Key{static_cast<EBuildPart>(R.Part),{R.Cell.X,R.Cell.Y},
            static_cast<ERBuildingLayout::EAxis>(R.Axis)};
        if(!Candidate.emplace(Key,static_cast<EBuildTier>(R.Tier)).second) return false;
    }
    if(!ValidateUpgrades(Snapshot,Candidate)) return false;
    Out.swap(Candidate);
    return true;
}
