#include "ERH2TestSave.h"

bool UERH2TestSave::Encode(const ERBuildingLayout::FOccupancySnapshot& Snapshot)
{
    using namespace ERBuildingLayout;
    std::vector<FBuildRequest> Requests;
    if(!TryMakeRestoreRequests(Snapshot,Requests)) return false;
    FOccupancy Validated;
    if(Validated.Restore(Snapshot)!=ERestoreResult::Success) return false;
    const auto C=Validated.Capture();
    Version=16; // isolated file schema; logical occupancy remains v3
    Foundations.Reset();Edges.Reset();Roofs.Reset();ClosedDoorRecords.Reset();UpgradeRecords.Reset();FurnitureRecords.Reset();UpperEdges.Reset();UpperRoofs.Reset();UpperClosedDoorRecords.Reset();UpperUpgradeRecords.Reset();UpperFurnitureRecords.Reset();
    bExplicitUtilities=false;UtilityLinks.Reset();bSeparateUtilities=false;WaterUtilityLinks.Reset();bTestClaims=false;ClaimRecords.Reset();
    bHasTestWallet=false;WalletAmounts=FIntVector::ZeroValue;SaveGeneration=0;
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
    if(Version!=1 && Version!=2 && Version!=3 && Version!=4 && Version!=5 && Version!=6 && Version!=7 && Version!=8 && Version!=9 && Version!=10 && Version!=11 && Version!=12 && Version!=13 && Version!=14 && Version!=15 && Version!=16) return false;
    if((Version<7 && bHasTestWallet) || (!bHasTestWallet && (WalletAmounts!=FIntVector::ZeroValue || SaveGeneration!=0))) return false;
    const int64 Count=static_cast<int64>(Foundations.Num())+Edges.Num()+Roofs.Num();
    if(Count>static_cast<int64>(MaxIsolatedSavePieces)) return false;
    FOccupancySnapshot Candidate;
    Candidate.Version=Version>=4?FOccupancySnapshot::CurrentVersion:static_cast<uint32>(Version);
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

bool UERH2TestSave::EncodeFurniture(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
    const ERBuildingLayout::FFurnishings& Furniture)
{
    using namespace ERBuildingLayout;
    if(Furniture.size()>MaxIsolatedSavePieces || Snapshot.Foundations.size()+Snapshot.Edges.size()+Snapshot.Roofs.size()+Furniture.size()>MaxIsolatedSavePieces ||
        (!bHasTestWallet && (HasFurnitureStock(Furniture) || HasGeneratorCharge(Furniture))) || !ValidateFurnishings(Snapshot,Furniture)) return false;
    FurnitureRecords.Reset();
    for(const auto& P:Furniture)
    {
        FERH2SavedFurniture R;
        R.Cell=FIntPoint(P.first.X,P.first.Y);
        R.Kind=static_cast<uint8>(P.second.Kind);
        R.Water=P.second.Water;R.Growth=P.second.Growth;R.Charge=P.second.Charge;
        R.StockWood=P.second.Stock[0];R.StockStone=P.second.Stock[1];R.StockMetal=P.second.Stock[2];
        FurnitureRecords.Add(R);
    }
    return true;
}

bool UERH2TestSave::DecodeFurniture(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
    ERBuildingLayout::FFurnishings& Out) const
{
    using namespace ERBuildingLayout;
    if((Version<4 && FurnitureRecords.Num()!=0) || FurnitureRecords.Num()>static_cast<int32>(MaxIsolatedSavePieces) ||
        Snapshot.Foundations.size()+Snapshot.Edges.size()+Snapshot.Roofs.size()+static_cast<std::size_t>(FurnitureRecords.Num())>MaxIsolatedSavePieces) return false;
    FFurnishings Candidate;
    for(const auto& R:FurnitureRecords)
    {
        if(Version<5 && (R.Water!=0 || R.Growth!=0)) return false;
        if(Version<15 && R.Kind==static_cast<uint8>(EFurniture::Greenhouse)) return false;
        if(Version<16 && IsDock(static_cast<EFurniture>(R.Kind))) return false;
        if((Version<11 && (R.Charge!=0 || R.Kind==static_cast<uint8>(EFurniture::Generator))) ||
            (!bHasTestWallet && R.Charge!=0)) return false;
        if((Version<7 || !bHasTestWallet) && (R.StockWood!=0 || R.StockStone!=0 || R.StockMetal!=0)) return false;
        if(!Candidate.emplace(FCell{R.Cell.X,R.Cell.Y},FFurnitureRecord{static_cast<EFurniture>(R.Kind),{R.StockWood,R.StockStone,R.StockMetal},R.Water,R.Growth,R.Charge}).second) return false;
    }
    if(!ValidateFurnishings(Snapshot,Candidate)) return false;
    Out.swap(Candidate);
    return true;
}

bool UERH2TestSave::EncodeUpper(const ERBuildingLayout::FOccupancySnapshot& Base,
    const ERBuildingLayout::FFurnishings& Furniture,const ERBuildingLayout::FUpperStorey& Upper)
{
    using namespace ERBuildingLayout;
    FOccupancy Check;
    if(Base.Foundations.size()+Base.Edges.size()+Base.Roofs.size()+Furniture.size()+Upper.Count()>MaxIsolatedSavePieces ||
        (!bHasTestWallet && HasFurnitureStock(Upper.Furniture)) ||
        !TryMakeUpperLayout(Base,Furniture,Upper,Check)) return false;
    UpperEdges.Reset();UpperRoofs.Reset();UpperClosedDoorRecords.Reset();UpperUpgradeRecords.Reset();UpperFurnitureRecords.Reset();
    for(const auto& E:Upper.Edges)
    {
        FERH2SavedEdge R;R.Cell=FIntPoint(E.Key.Cell.X,E.Key.Cell.Y);
        R.Axis=static_cast<uint8>(E.Key.Axis);R.Part=static_cast<uint8>(E.Part);UpperEdges.Add(R);
    }
    for(const auto C:Upper.Roofs) UpperRoofs.Add(FIntPoint(C.X,C.Y));
    for(const auto& Key:Upper.ClosedDoors)
    {
        FERH2SavedEdge R;R.Cell=FIntPoint(Key.Cell.X,Key.Cell.Y);
        R.Axis=static_cast<uint8>(Key.Axis);R.Part=static_cast<uint8>(EEdgePart::DoorFrame);
        UpperClosedDoorRecords.Add(R);
    }
    for(const auto& P:Upper.Upgrades)
    {
        FERH2SavedUpgrade R;
        R.Cell=FIntPoint(P.first.Cell.X,P.first.Cell.Y);R.Axis=static_cast<uint8>(P.first.Axis);
        R.Part=static_cast<uint8>(P.first.Part);R.Tier=static_cast<uint8>(P.second);
        UpperUpgradeRecords.Add(R);
    }
    for(const auto& P:Upper.Furniture)
    {
        FERH2SavedFurniture R;R.Cell=FIntPoint(P.first.X,P.first.Y);R.Kind=static_cast<uint8>(P.second.Kind);
        R.StockWood=P.second.Stock[0];R.StockStone=P.second.Stock[1];R.StockMetal=P.second.Stock[2];
        UpperFurnitureRecords.Add(R);
    }
    return true;
}
bool UERH2TestSave::DecodeUpper(const ERBuildingLayout::FOccupancySnapshot& Base,
    const ERBuildingLayout::FFurnishings& Furniture,ERBuildingLayout::FUpperStorey& Out) const
{
    using namespace ERBuildingLayout;
    if((Version<6 && (UpperEdges.Num()!=0 || UpperRoofs.Num()!=0)) ||
        UpperEdges.Num()>static_cast<int32>(MaxIsolatedSavePieces) || UpperRoofs.Num()>static_cast<int32>(MaxIsolatedSavePieces)) return false;
    if((Version<8 && UpperClosedDoorRecords.Num()!=0) ||
        UpperClosedDoorRecords.Num()>UpperEdges.Num()) return false;
    if((Version<9 && UpperUpgradeRecords.Num()!=0) ||
        static_cast<int64>(UpperUpgradeRecords.Num())>static_cast<int64>(UpperEdges.Num())+UpperRoofs.Num()) return false;
    if((Version<10 && UpperFurnitureRecords.Num()!=0) ||
        UpperFurnitureRecords.Num()>static_cast<int32>(MaxIsolatedSavePieces)) return false;
    FUpperStorey Candidate;
    for(const auto& R:UpperFurnitureRecords)
    {
        if(R.Water!=0 || R.Growth!=0 || R.Charge!=0 || (!bHasTestWallet && (R.StockWood!=0 || R.StockStone!=0 || R.StockMetal!=0))) return false;
        if(!Candidate.Furniture.emplace(FCell{R.Cell.X,R.Cell.Y},FFurnitureRecord{static_cast<EFurniture>(R.Kind),
            {R.StockWood,R.StockStone,R.StockMetal}}).second) return false;
    }
    for(const auto& R:UpperUpgradeRecords)
    {
        const FPieceKey Key{static_cast<EBuildPart>(R.Part),{R.Cell.X,R.Cell.Y},static_cast<ERBuildingLayout::EAxis>(R.Axis)};
        if(!Candidate.Upgrades.emplace(Key,static_cast<EBuildTier>(R.Tier)).second) return false;
    }
    for(const auto& R:UpperClosedDoorRecords)
    {
        if(R.Part!=static_cast<uint8>(EEdgePart::DoorFrame) ||
            !Candidate.ClosedDoors.insert({{R.Cell.X,R.Cell.Y},static_cast<ERBuildingLayout::EAxis>(R.Axis)}).second) return false;
    }
    for(const auto& R:UpperEdges)
        Candidate.Edges.push_back({{{R.Cell.X,R.Cell.Y},static_cast<ERBuildingLayout::EAxis>(R.Axis)},static_cast<EEdgePart>(R.Part)});
    for(const auto& C:UpperRoofs) Candidate.Roofs.push_back({C.X,C.Y});
    FOccupancy Check;
    if(Base.Foundations.size()+Base.Edges.size()+Base.Roofs.size()+Furniture.size()+Candidate.Count()>MaxIsolatedSavePieces ||
        !TryMakeUpperLayout(Base,Furniture,Candidate,Check)) return false;
    Out=std::move(Candidate);return true;
}

bool UERH2TestSave::EncodeWallet(const ERBuildingLayout::FTestWallet& Wallet)
{
    if(Version!=16 || !Wallet.IsValid()) return false;
    WalletAmounts=FIntVector(Wallet.Amounts[0],Wallet.Amounts[1],Wallet.Amounts[2]);
    bHasTestWallet=true;
    return true;
}
bool UERH2TestSave::DecodeWallet(ERBuildingLayout::FTestWallet& Out) const
{
    if((Version!=7 && Version!=8 && Version!=9 && Version!=10 && Version!=11 && Version!=12 && Version!=13 && Version!=14 && Version!=15 && Version!=16) || !bHasTestWallet) return false;
    ERBuildingLayout::FTestWallet Candidate{{WalletAmounts.X,WalletAmounts.Y,WalletAmounts.Z}};
    if(!Candidate.IsValid()) return false;
    Out=Candidate;return true;
}

bool UERH2TestSave::EncodeUtilityNetwork(const ERBuildingLayout::FOccupancySnapshot& S,
    const ERBuildingLayout::FUtilityNetwork& Network)
{
    using namespace ERBuildingLayout;
    if(Version!=16 || !ValidateUtilityNetwork(S,Network)) return false;
    bExplicitUtilities=Network.Explicit;bSeparateUtilities=Network.Separate;
    UtilityLinks.Reset();WaterUtilityLinks.Reset();
    const auto EncodeLinks=[](const FClosedDoors& Links,TArray<FERH2SavedEdge>& Records)
    {
        for(const auto& K:Links)
        {
            FERH2SavedEdge R;R.Cell=FIntPoint(K.Cell.X,K.Cell.Y);
            R.Axis=static_cast<uint8>(K.Axis);R.Part=0;Records.Add(R);
        }
    };
    EncodeLinks(Network.Links,UtilityLinks);EncodeLinks(Network.WaterLinks,WaterUtilityLinks);
    return true;
}
bool UERH2TestSave::DecodeUtilityNetwork(const ERBuildingLayout::FOccupancySnapshot& S,
    ERBuildingLayout::FUtilityNetwork& Out) const
{
    using namespace ERBuildingLayout;
    if((Version<12 && (bExplicitUtilities || UtilityLinks.Num()!=0)) ||
        (Version<14 && (bSeparateUtilities || WaterUtilityLinks.Num()!=0)) ||
        static_cast<int64>(UtilityLinks.Num())+WaterUtilityLinks.Num()>static_cast<int64>(MaxIsolatedSavePieces)) return false;
    FUtilityNetwork Candidate;Candidate.Explicit=bExplicitUtilities;Candidate.Separate=bSeparateUtilities;
    const auto DecodeLinks=[](const TArray<FERH2SavedEdge>& Records,FClosedDoors& Links)
    {
        for(const auto& R:Records)
            if(R.Part!=0 || !Links.insert({{R.Cell.X,R.Cell.Y},static_cast<ERBuildingLayout::EAxis>(R.Axis)}).second) return false;
        return true;
    };
    if(!DecodeLinks(UtilityLinks,Candidate.Links) || !DecodeLinks(WaterUtilityLinks,Candidate.WaterLinks)) return false;
    if(!ValidateUtilityNetwork(S,Candidate)) return false;
    Out=std::move(Candidate);return true;
}

bool UERH2TestSave::EncodeClaims(const ERBuildingLayout::FOccupancySnapshot& S,const ERBuildingLayout::FClaims& Claims)
{
    using namespace ERBuildingLayout;
    if(Version!=16 || !ValidateClaims(S,Claims)) return false;
    bTestClaims=Claims.Enabled;ClaimRecords.Reset();
    for(const auto& P:Claims.Owners)
    {
        FERH2SavedClaim R;R.Cell=FIntPoint(P.first.X,P.first.Y);R.Owner=P.second;
        ClaimRecords.Add(R);
    }
    return true;
}
bool UERH2TestSave::DecodeClaims(const ERBuildingLayout::FOccupancySnapshot& S,ERBuildingLayout::FClaims& Out) const
{
    using namespace ERBuildingLayout;
    if((Version<13 && (bTestClaims || ClaimRecords.Num()!=0)) ||
        ClaimRecords.Num()>static_cast<int32>(MaxIsolatedSavePieces)) return false;
    FClaims Candidate;Candidate.Enabled=bTestClaims;
    for(const auto& R:ClaimRecords)
        if(!Candidate.Owners.emplace(FCell{R.Cell.X,R.Cell.Y},R.Owner).second) return false;
    if(!ValidateClaims(S,Candidate)) return false;
    Out=std::move(Candidate);return true;
}
