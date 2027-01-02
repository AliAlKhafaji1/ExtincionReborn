#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ERInventoryComponent.h"
#include "ERPlayerSave.generated.h"

UCLASS()
class UERPlayerSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Version = 1;
    UPROPERTY() FString Map;
    UPROPERTY() FString WorldTitle;
    UPROPERTY() int64 CreatedAt=0;
    UPROPERTY() int64 SavedAt=0;
    UPROPERTY() double Played=0;
    UPROPERTY() int32 Minutes=5;
    UPROPERTY() bool Cycle=true;
    UPROPERTY() bool Climate=true;
    UPROPERTY() float ForecastTimer=0;
    UPROPERTY() float ForecastRoll=0;
    UPROPERTY() TMap<FString,FVector2D> Harvested;
    UPROPERTY() TArray<double> AquaticState;
    UPROPERTY() FVector Position = FVector::ZeroVector;
    UPROPERTY() FRotator View = FRotator::ZeroRotator;
    UPROPERTY() TArray<FERInventoryItem> Slots;
    UPROPERTY() TArray<FName> Bar;
    UPROPERTY() int32 Selected = INDEX_NONE;
    UPROPERTY() bool bPack = false;
    UPROPERTY() TArray<FGuid> ToolLinks;
    UPROPERTY() TArray<FERInventoryItem> Stored;
    UPROPERTY() TArray<FERPlacedChest> Chests;
    UPROPERTY() TMap<FName,FTransform> StationPoses;
    UPROPERTY() TArray<FTransform> Floors58;
    UPROPERTY() TArray<FVector4> Crops58;
    UPROPERTY() TArray<FERGroundStack> Ground;
    UPROPERTY() TMap<FName,FName> Clothing;
    UPROPERTY() bool bLargePack=false;
    UPROPERTY() bool bBoots = false;
    UPROPERTY() int32 XP = 0;
    UPROPERTY() FIntVector Training63 = FIntVector::ZeroValue;
    UPROPERTY() FString Tribe63;
    UPROPERTY() FVector Camp63 = FVector::ZeroVector;
    UPROPERTY() bool bCamp63 = false;

    UPROPERTY() float Health = 100;
    UPROPERTY() float Hunger = 100;
    UPROPERTY() float Thirst = 100;
    UPROPERTY() float Stamina = 100;

    bool ValidFor(const FString& WorldName, int32 BaseSize) const;
    static UERPlayerSave* Read(const FString& Slot, const FString& WorldName, int32 BaseSize);
};
