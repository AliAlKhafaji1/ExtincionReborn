#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ERBuildingRestore.h"
#include "ERH2TestSave.generated.h"

USTRUCT()
struct FERH2SavedEdge
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY(SaveGame) uint8 Axis=0;
    UPROPERTY(SaveGame) uint8 Part=0;
};

// Separate test save; never used by existing player or world saves.
UCLASS()
class EXTINCTIONREBORN_API UERH2TestSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Version=2;
    UPROPERTY(SaveGame) FString MapName;
    UPROPERTY(SaveGame) FTransform Grid=FTransform::Identity;
    UPROPERTY(SaveGame) TArray<FIntPoint> Foundations;
    UPROPERTY(SaveGame) TArray<FERH2SavedEdge> Edges;
    UPROPERTY(SaveGame) TArray<FIntPoint> Roofs;

    bool Encode(const ERBuildingLayout::FOccupancySnapshot& Snapshot);
    bool Decode(ERBuildingLayout::FOccupancySnapshot& Out) const;
};
