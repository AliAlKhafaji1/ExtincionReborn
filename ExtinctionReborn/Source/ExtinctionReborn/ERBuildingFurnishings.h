#pragma once
#include "ERBuildingPlacement.h"
#include <array>
#include <numeric>

namespace ERBuildingLayout
{
    enum class EFurniture : std::uint8_t { Chest, Table, Bed, SolarPanel, Lamp, WaterTank, Planter, StairNorth, StairEast, StairSouth, StairWest, BridgeNorthSouth, BridgeEastWest, Generator, Greenhouse, DockNorth, DockEast, DockSouth, DockWest };
    enum class EStoredResource : std::uint8_t { Wood, Stone, Metal };
    constexpr int ChestCapacity=100;
    constexpr int TankCapacity=100;
    constexpr int MatureGrowth=3;
    constexpr int GeneratorChargeCapacity=5;
    constexpr double FurnitureAnchorZ=45.0;
    struct FFurnitureRecord
    {
        EFurniture Kind=EFurniture::Chest;
        std::array<int,3> Stock{};
        int Water=0;
        int Growth=0;
        int Charge=0;
        int Total() const { return std::accumulate(Stock.begin(),Stock.end(),0); }
    };
    using FFurnishings=std::map<FCell,FFurnitureRecord,FCellLess>;
    using FDockWaterCells=std::set<FCell,FCellLess>;
    constexpr std::size_t MaxDockWaterCells=512;
    struct FFurnishRequest
    {
        EFurniture Kind=EFurniture::Chest;
        EBuildAction Action=EBuildAction::Place;
        FPoint3 Source,Target;
    };
    inline bool IsGrowingFurniture(EFurniture Kind)
    {return Kind==EFurniture::Planter || Kind==EFurniture::Greenhouse;}
    constexpr int FurnishCost(EFurniture Kind)
    {
        switch(Kind)
        {
        case EFurniture::Chest: return 12;
        case EFurniture::Table: return 8;
        case EFurniture::Bed: return 10;
        case EFurniture::SolarPanel: return 12;
        case EFurniture::Lamp: return 6;
        case EFurniture::WaterTank: return 12;
        case EFurniture::Planter: return 8;
        case EFurniture::Generator: return 18;
        case EFurniture::Greenhouse: return 24;
        case EFurniture::StairNorth: case EFurniture::StairEast:
        case EFurniture::StairSouth: case EFurniture::StairWest: return 18;
        case EFurniture::BridgeNorthSouth: case EFurniture::BridgeEastWest: return 20;
        case EFurniture::DockNorth: case EFurniture::DockEast:
        case EFurniture::DockSouth: case EFurniture::DockWest: return 16;
        }
        return 0;
    }
    inline bool IsStair(EFurniture Kind)
    {return Kind>=EFurniture::StairNorth && Kind<=EFurniture::StairWest;}
    inline ESide StairSide(EFurniture Kind)
    {return static_cast<ESide>(static_cast<std::uint8_t>(Kind)-static_cast<std::uint8_t>(EFurniture::StairNorth));}
    inline bool StairSupported(const FOccupancy& Layout,FCell Cell,EFurniture Kind)
    {
        if(!IsStair(Kind)) return true;
        FCell Neighbor;
        return Layout.HasFoundation(Cell) && !Layout.HasRoof(Cell) &&
            TryAdjacent(Cell,StairSide(Kind),Neighbor) && Layout.HasRoof(Neighbor);
    }
    inline bool IsBridge(EFurniture Kind)
    {return Kind==EFurniture::BridgeNorthSouth || Kind==EFurniture::BridgeEastWest;}
    inline bool IsDock(EFurniture Kind)
    {return Kind>=EFurniture::DockNorth && Kind<=EFurniture::DockWest;}
    // Orientation names the existing bank, not the outward direction.
    inline ESide DockBankSide(EFurniture Kind)
    {return static_cast<ESide>(static_cast<std::uint8_t>(Kind)-static_cast<std::uint8_t>(EFurniture::DockNorth));}
    inline bool ValidateDockWater(const FFurnishings& Furniture,const FDockWaterCells& Water)
    {
        if(Water.size()>MaxDockWaterCells) return false;
        for(const auto& C:Water) if(!IsValid(C)) return false;
        for(const auto& P:Furniture) if(IsDock(P.second.Kind) && Water.count(P.first)==0) return false;
        return true;
    }
    inline ESide OppositeSide(ESide Side)
    {return static_cast<ESide>((static_cast<unsigned>(Side)+2)%4);}
    inline bool BridgeMatches(EFurniture Kind,ESide Side)
    {
        return Kind==EFurniture::BridgeNorthSouth?(Side==ESide::North || Side==ESide::South):
            Kind==EFurniture::BridgeEastWest && (Side==ESide::East || Side==ESide::West);
    }
    inline bool FurnitureSupported(const FOccupancy& Layout,FCell Cell,EFurniture Kind)
    {
        if(IsDock(Kind))
        {
            if(!IsValid(Cell) || Layout.HasFoundation(Cell) || Layout.HasRoof(Cell)) return false;
            for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
            {
                FCell Neighbor;
                EEdgePart Part;
                if(Layout.TryGetEdge(Cell,Side,Part)) return false;
                const bool HasBank=TryAdjacent(Cell,Side,Neighbor) && Layout.HasFoundation(Neighbor);
                if(HasBank!=(Side==DockBankSide(Kind))) return false;
            }
            return true;
        }
        if(!IsBridge(Kind)) return Layout.HasFoundation(Cell) && StairSupported(Layout,Cell,Kind) &&
            (Kind!=EFurniture::Greenhouse || !Layout.HasRoof(Cell));
        if(Layout.HasFoundation(Cell) || Layout.HasRoof(Cell)) return false;
        const ESide Forward=Kind==EFurniture::BridgeNorthSouth?ESide::North:ESide::East;
        for(auto Side:{Forward,OppositeSide(Forward)})
        {
            FCell Bank;
            EEdgePart Part;
            if(!TryAdjacent(Cell,Side,Bank) || !Layout.HasFoundation(Bank) ||
                Layout.TryGetEdge(Bank,OppositeSide(Side),Part)) return false;
        }
        // No lateral wall/rail occupying the gap's edges either.
        for(auto Side:{ESide::North,ESide::East,ESide::South,ESide::West})
        {
            EEdgePart Part;
            if(Layout.TryGetEdge(Cell,Side,Part)) return false;
        }
        return true;
    }
    // A one-cell bridge links its two existing banks. No chained floating bridges.
    inline bool TryConnectedFoundation(const FOccupancy& Layout,const FFurnishings& Furniture,FCell Cell,
        ESide Side,FCell& Out)
    {
        FCell Neighbor;
        if(!TryAdjacent(Cell,Side,Neighbor)) return false;
        if(Layout.HasFoundation(Neighbor)){Out=Neighbor;return true;}
        const auto It=Furniture.find(Neighbor);
        if(It==Furniture.end() || !BridgeMatches(It->second.Kind,Side) ||
            !FurnitureSupported(Layout,Neighbor,It->second.Kind)) return false;
        FCell Bank;
        if(!TryAdjacent(Neighbor,Side,Bank) || !Layout.HasFoundation(Bank)) return false;
        Out=Bank;return true;
    }
    inline bool TryResolveFurniture(const FFurnishRequest& R,FCell& Out)
    {
        if(FurnishCost(R.Kind)==0 || (R.Action!=EBuildAction::Place && R.Action!=EBuildAction::Remove) ||
            !Finite(R.Source) || !Finite(R.Target) || !Within(R.Source,R.Target,BuildReachCm)) return false;
        FCell Cell;
        if(!TrySnap({}, {R.Target.X,R.Target.Y},Cell)) return false;
        const FPoint3 Anchor{Cell.X*CellSizeCm,Cell.Y*CellSizeCm,FurnitureAnchorZ};
        if(!Within(R.Target,Anchor,SnapRadiusCm) || !Within(R.Source,Anchor,BuildReachCm)) return false;
        Out=Cell;return true;
    }
    inline bool ValidateFurnishings(const FOccupancySnapshot& S,const FFurnishings& Furniture)
    {
        FOccupancy Layout;
        if(Layout.Restore(S)!=ERestoreResult::Success) return false;
        for(const auto& P:Furniture)
        {
            if(FurnishCost(P.second.Kind)==0 || !FurnitureSupported(Layout,P.first,P.second.Kind)) return false;
            for(int N:P.second.Stock) if(N<0 || N>ChestCapacity) return false;
            if(P.second.Water<0 || P.second.Water>TankCapacity || P.second.Growth<0 || P.second.Growth>MatureGrowth ||
                (P.second.Kind!=EFurniture::WaterTank && P.second.Water!=0) ||
                (!IsGrowingFurniture(P.second.Kind) && P.second.Growth!=0)) return false;
            if(P.second.Charge<0 || P.second.Charge>GeneratorChargeCapacity ||
                (P.second.Kind!=EFurniture::Generator && P.second.Charge!=0)) return false;
            if(P.second.Total()>ChestCapacity ||
                (P.second.Kind!=EFurniture::Chest && P.second.Total()!=0)) return false;
        }
        return true;
    }
    inline bool HasFurnitureStock(const FFurnishings& Furniture)
    {
        for(const auto& P:Furniture) for(int N:P.second.Stock) if(N!=0) return true;
        return false;
    }
    inline bool HasGeneratorCharge(const FFurnishings& Furniture)
    {
        for(const auto& P:Furniture) if(P.second.Charge!=0) return true;
        return false;
    }
    // A compact grow cabinet: independent frame and cover groups so the UE
    // renderer can use an approved transparent material without changing collision.
    inline bool TryGreenhouseGeometry(FCell Cell,std::vector<FBox>& FrameOut,std::vector<FBox>& CoverOut)
    {
        if(!IsValid(Cell)) return false;
        const double X=Cell.X*CellSizeCm,Y=Cell.Y*CellSizeCm;
        std::vector<FBox> Frame{{X,Y,22,190,140,44}};
        for(int DX:{-1,1}) for(int DY:{-1,1})
            Frame.push_back({X+DX*91,Y+DY*66,88,8,8,88});
        for(int D:{-1,1})
        {
            Frame.push_back({X,Y+D*66,132,190,8,8});
            Frame.push_back({X+D*91,Y,132,8,124,8});
        }
        std::vector<FBox> Cover{{X,Y,132,174,124,3}};
        for(int D:{-1,1})
        {
            Cover.push_back({X+D*91,Y,86,3,124,76});
            Cover.push_back({X,Y+D*66,86,174,3,76});
        }
        FrameOut.swap(Frame);CoverOut.swap(Cover);return true;
    }
    // Provisional box geometry, intentionally bounded within the 3m foundation.
    inline bool TryFurnitureGeometry(FCell Cell,EFurniture Kind,std::vector<FBox>& Out)
    {
        if(!IsValid(Cell) || FurnishCost(Kind)==0) return false;
        const double X=Cell.X*CellSizeCm,Y=Cell.Y*CellSizeCm;
        std::vector<FBox> Result;
        if(Kind==EFurniture::Chest) Result={{X,Y,35,110,65,70}};
        else if(Kind==EFurniture::Bed)
        {
            Result={{X,Y,22,105,205,44},{X,Y+94,55,105,16,66}};
        }
        else if(IsBridge(Kind) || IsDock(Kind))
        {
            const bool AlongX=Kind==EFurniture::BridgeEastWest ||
                (IsDock(Kind) && (DockBankSide(Kind)==ESide::East || DockBankSide(Kind)==ESide::West));
            Result.push_back({X,Y,-10,AlongX?300.0:150.0,AlongX?150.0:300.0,20});
            for(int Side:{-1,1})
                Result.push_back({X+(AlongX?0:Side*70.0),Y+(AlongX?Side*70.0:0),45,
                    AlongX?300.0:10.0,AlongX?10.0:300.0,90});
        }
        else if(IsStair(Kind))
        {
            constexpr int Steps=15;
            constexpr double StepDepth=CellSizeCm/Steps;
            constexpr double Rise=(WallHeightCm+RoofDepthCm)/Steps;
            const auto Side=StairSide(Kind);
            const bool AlongX=Side==ESide::East || Side==ESide::West;
            const double Sign=(Side==ESide::North || Side==ESide::East)?1.0:-1.0;
            for(int I=0;I<Steps;++I)
            {
                const double Offset=Sign*(-CellSizeCm/2+(I+0.5)*StepDepth);
                const double Height=(I+1)*Rise;
                Result.push_back({X+(AlongX?Offset:0),Y+(AlongX?0:Offset),Height/2,
                    AlongX?StepDepth:110,AlongX?110:StepDepth,Height});
            }
        }
        else if(Kind==EFurniture::SolarPanel)
            Result={{X,Y,25,30,30,50},{X,Y,55,150,90,10}};
        else if(Kind==EFurniture::Lamp)
            Result={{X,Y,5,45,45,10},{X,Y,37,8,8,64},{X,Y,75,30,30,12}};
        else if(Kind==EFurniture::WaterTank)
            Result={{X,Y,55,100,100,110}};
        else if(Kind==EFurniture::Generator)
            Result={{X,Y,30,110,75,60},{X,Y,65,75,45,10}};
        else if(Kind==EFurniture::Planter)
            Result={{X,Y,20,140,100,40}};
        else if(Kind==EFurniture::Greenhouse)
        {
            std::vector<FBox> Cover;
            if(!TryGreenhouseGeometry(Cell,Result,Cover)) return false;
            Result.insert(Result.end(),Cover.begin(),Cover.end());
        }
        else
        {
            Result.push_back({X,Y,80,130,80,10});
            for(int DX:{-1,1}) for(int DY:{-1,1})
                Result.push_back({X+DX*55,Y+DY*30,37.5,10,10,75});
        }
        Out.swap(Result);
        return true;
    }
    enum class EFurnishStatus : std::uint8_t
    { Success, Invalid, Unsupported, Occupied, Missing, NotEmpty, Blocked, InsufficientWood, StageRejected, PaymentRejected };
    struct FFurnishOutcome { EFurnishStatus Status=EFurnishStatus::Invalid; int Cost=0; };
    template<class TClear>
    FFurnishOutcome PrepareFurnish(const FOccupancySnapshot& S,const FFurnishings& Furniture,
        const FFurnishRequest& R,int AvailableWood,TClear&& Clear,FFurnishings& Out,const FDockWaterCells& DockWater={})
    {
        FCell Cell;
        if(!TryResolveFurniture(R,Cell) || !ValidateFurnishings(S,Furniture)) return {};
        FOccupancy Layout;Layout.Restore(S);
        if(!FurnitureSupported(Layout,Cell,R.Kind)) return {EFurnishStatus::Unsupported};
        auto Candidate=Furniture;
        const auto It=Candidate.find(Cell);
        const int Cost=R.Action==EBuildAction::Place?FurnishCost(R.Kind):0;
        if(R.Action==EBuildAction::Place)
        {
            if(It!=Candidate.end()) return {EFurnishStatus::Occupied,Cost};
            if(IsDock(R.Kind) && (DockWater.count(Cell)==0 || DockWater.size()>MaxDockWaterCells))
                return {EFurnishStatus::Unsupported,Cost};
            if(AvailableWood<Cost) return {EFurnishStatus::InsufficientWood,Cost};
            std::vector<FBox> Boxes;
            if(!TryFurnitureGeometry(Cell,R.Kind,Boxes)) return {};
            for(const auto& Box:Boxes) if(!Clear(Box)) return {EFurnishStatus::Blocked,Cost};
            Candidate.emplace(Cell,FFurnitureRecord{R.Kind,{}});
        }
        else
        {
            if(It==Candidate.end() || It->second.Kind!=R.Kind) return {EFurnishStatus::Missing};
            if(It->second.Total()!=0) return {EFurnishStatus::NotEmpty};
            Candidate.erase(It);
        }
        if(!ValidateDockWater(Candidate,DockWater)) return {EFurnishStatus::Unsupported,Cost};
        Out.swap(Candidate);
        return {EFurnishStatus::Success,Cost};
    }
    template<class TClear,class TStage,class TDiscard,class TDebit,class TPublish>
    FFurnishOutcome CommitFurnish(const FOccupancySnapshot& S,FFurnishings& Furniture,
        const FFurnishRequest& R,int AvailableWood,TClear&& Clear,TStage&& Stage,
        TDiscard&& Discard,TDebit&& Debit,TPublish&& Publish,const FDockWaterCells& DockWater={})
    {
        FFurnishings Candidate;
        auto Result=PrepareFurnish(S,Furniture,R,AvailableWood,Clear,Candidate,DockWater);
        if(Result.Status!=EFurnishStatus::Success) return Result;
        if(!Stage(Candidate)) {Discard();Result.Status=EFurnishStatus::StageRejected;return Result;}
        if(Result.Cost && !Debit(Result.Cost)) {Discard();Result.Status=EFurnishStatus::PaymentRejected;return Result;}
        Furniture.swap(Candidate);Publish();
        return Result;
    }
    enum class EStorageStatus : std::uint8_t
    { Success, Invalid, Missing, Full, InsufficientStock, InventoryRejected };
    // Transfer only fungible raw resources; inventory callback must commit exactly Amount or none.
    template<class TTransfer>
    EStorageStatus TransferStorage(FFurnishings& Furniture,FCell Cell,EStoredResource Resource,
        int Amount,bool Deposit,TTransfer&& Transfer)
    {
        const auto I=static_cast<std::size_t>(Resource);
        if(!IsValid(Cell) || I>=3 || Amount<=0 || Amount>ChestCapacity) return EStorageStatus::Invalid;
        auto It=Furniture.find(Cell);
        if(It==Furniture.end() || It->second.Kind!=EFurniture::Chest) return EStorageStatus::Missing;
        auto& Stock=It->second.Stock;
        for(int N:Stock) if(N<0 || N>ChestCapacity) return EStorageStatus::Invalid;
        if(It->second.Total()>ChestCapacity) return EStorageStatus::Invalid;
        if(Deposit && Amount>ChestCapacity-It->second.Total()) return EStorageStatus::Full;
        if(!Deposit && Amount>Stock[I]) return EStorageStatus::InsufficientStock;
        if(!Transfer(Resource,Amount,Deposit)) return EStorageStatus::InventoryRejected;
        Stock[I]+=Deposit?Amount:-Amount;
        return EStorageStatus::Success;
    }
}
