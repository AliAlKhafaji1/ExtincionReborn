#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ERBuildingRestore.h"
#include "ERBuildingDoors.h"
#include "ERBuildingUpgrades.h"
#include "ERBuildingFurnishings.h"
#include "ERBuildingUpperStorey.h"
#include "ERBuildingTestWallet.h"
#include "ERBuildingUtilities.h"
#include "ERBuildingClaims.h"
#include "ERH2TestSave.generated.h"

USTRUCT()
struct FERH2SavedEdge
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) uint8 Axis=0;
    UPROPERTY(SaveGame) uint8 Part=0;
};

USTRUCT()
struct FERH2SavedUpgrade
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) uint8 Axis=0;
    UPROPERTY(SaveGame) uint8 Part=0;
    UPROPERTY(SaveGame) uint8 Tier=0;
};

USTRUCT()
struct FERH2SavedFurniture
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) uint8 Kind=0;
    UPROPERTY(SaveGame) int32 Water=0;
    UPROPERTY(SaveGame) int32 Growth=0;
    UPROPERTY(SaveGame) int32 StockWood=0;
    UPROPERTY(SaveGame) int32 StockStone=0;
    UPROPERTY(SaveGame) int32 StockMetal=0;
    UPROPERTY(SaveGame) int32 Charge=0;
};

USTRUCT()
struct FERH2SavedClaim
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) int32 Owner=0;
};

// Separate test save; never used by existing player or world saves.
UCLASS()
class EXTINCTIONREBORN_API UERH2TestSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Version=14;
    UPROPERTY(SaveGame) FString MapName;
    UPROPERTY(SaveGame) FTransform Grid=FTransform::Identity;
    UPROPERTY(SaveGame) TArray<FIntPoint> Foundations;
    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> Edges;
    UPROPERTY(SaveGame) TArray<FIntPoint> Roofs;

    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> ClosedDoorRecords;
    UPROPERTY(SaveGame) TArray<FERH2SavedUpgrade> UpgradeRecords;
    UPROPERTY(SaveGame) TArray<FERH2SavedFurniture> FurnitureRecords;
    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> UpperEdges;
    UPROPERTY(SaveGame) TArray<FIntPoint> UpperRoofs;
    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> UpperClosedDoorRecords;
    UPROPERTY(SaveGame) TArray<FERH2SavedUpgrade> UpperUpgradeRecords;
    UPROPERTY(SaveGame) TArray<FERH2SavedFurniture> UpperFurnitureRecords;
    UPROPERTY(SaveGame) bool bTestClaims=false;
    UPROPERTY(SaveGame) TArray<FERH2SavedClaim> ClaimRecords;
    bool EncodeClaims(const ERBuildingLayout::FOccupancySnapshot& S,const ERBuildingLayout::FClaims& Claims);
    bool DecodeClaims(const ERBuildingLayout::FOccupancySnapshot& S,ERBuildingLayout::FClaims& Out) const;
    UPROPERTY(SaveGame) bool bExplicitUtilities=false;
    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> UtilityLinks;
    UPROPERTY(SaveGame) bool bSeparateUtilities=false;
    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> WaterUtilityLinks;
    bool EncodeUtilityNetwork(const ERBuildingLayout::FOccupancySnapshot& S,const ERBuildingLayout::FUtilityNetwork& Network);
    bool DecodeUtilityNetwork(const ERBuildingLayout::FOccupancySnapshot& S,ERBuildingLayout::FUtilityNetwork& Out) const;
    UPROPERTY(SaveGame) int32 SaveGeneration=0;
    UPROPERTY(SaveGame) bool bHasTestWallet=false;
    UPROPERTY(SaveGame) FIntVector WalletAmounts=FIntVector::ZeroValue;
    bool EncodeWallet(const ERBuildingLayout::FTestWallet& Wallet);
    bool DecodeWallet(ERBuildingLayout::FTestWallet& Out) const;
    bool EncodeUpper(const ERBuildingLayout::FOccupancySnapshot& Base,const ERBuildingLayout::FFurnishings& Furniture,const ERBuildingLayout::FUpperStorey& Upper);
    bool DecodeUpper(const ERBuildingLayout::FOccupancySnapshot& Base,const ERBuildingLayout::FFurnishings& Furniture,ERBuildingLayout::FUpperStorey& Out) const;
    bool EncodeFurniture(const ERBuildingLayout::FOccupancySnapshot& Snapshot,const ERBuildingLayout::FFurnishings& Furniture);
    bool DecodeFurniture(const ERBuildingLayout::FOccupancySnapshot& Snapshot,ERBuildingLayout::FFurnishings& Out) const;
    bool EncodeUpgrades(const ERBuildingLayout::FOccupancySnapshot& Snapshot,const ERBuildingLayout::FUpgradeState& Upgrades);
    bool DecodeUpgrades(const ERBuildingLayout::FOccupancySnapshot& Snapshot,ERBuildingLayout::FUpgradeState& Out) const;
    bool Encode(const ERBuildingLayout::FOccupancySnapshot& Snapshot);
    bool EncodeDoors(const ERBuildingLayout::FOccupancySnapshot& Snapshot,const ERBuildingLayout::FClosedDoors& Doors);
    bool DecodeDoors(const ERBuildingLayout::FOccupancySnapshot& Snapshot,ERBuildingLayout::FClosedDoors& Out) const;
    bool Decode(ERBuildingLayout::FOccupancySnapshot& Out) const;
};
