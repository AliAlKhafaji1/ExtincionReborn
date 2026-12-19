
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERWorldGenerator.generated.h"

UENUM()
enum class ERWorldBiome : uint8
{
    PineValley,
    Frostlands,
    VolcanicZone,
    LostCity,
    Badlands,
    PrimalJungle,
    SouthCoast
};

UCLASS()
class EXTINCTIONREBORN_API AERWorldGenerator : public AActor
{
    GENERATED_BODY()

public:

    AERWorldGenerator();

    // WORLD SETTINGS

    UPROPERTY(EditAnywhere, Category = "World|Settings")
    int32 WorldSeed = 2026;

    UPROPERTY(EditAnywhere, Category = "World|Settings")
    int32 HeightmapResolution = 8129;

    UPROPERTY(EditAnywhere, Category = "World|Settings")
    float WorldSizeKM = 16.0f;

    UPROPERTY(EditAnywhere, Category = "World|Settings")
    float LandscapeZScale = 400.0f;

    UPROPERTY(EditAnywhere, Category = "World|Settings")
    float TerrainDetail = 35.0f;

    // MOUNTAINS

    UPROPERTY(EditAnywhere, Category = "World|Mountains")
    float FrostlandsHeight = 950.0f;

    UPROPERTY(EditAnywhere, Category = "World|Mountains")
    float VolcanoHeight = 750.0f;

    UPROPERTY(EditAnywhere, Category = "World|Mountains")
    float PineValleyHeight = 220.0f;

    UPROPERTY(EditAnywhere, Category = "World|Mountains")
    float BadlandsHeight = 350.0f;

    UPROPERTY(EditAnywhere, Category = "World|Mountains")
    float JungleHeight = 280.0f;

    // WATER

    UPROPERTY(EditAnywhere, Category = "World|Water")
    float SeaDepth = 120.0f;

    UPROPERTY(EditAnywhere, Category = "World|Water")
    float RiverDepth = 18.0f;

    UPROPERTY(EditAnywhere, Category = "World|Water")
    float RiverWidth = 0.008f;

    // SPAWN AREA

    UPROPERTY(EditAnywhere, Category = "World|Spawn")
    bool bCreateFlatSpawnArea = true;

    UPROPERTY(EditAnywhere, Category = "World|Spawn",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SpawnCenterX = 0.5f;

    UPROPERTY(EditAnywhere, Category = "World|Spawn",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SpawnCenterY = 0.5f;

    UPROPERTY(EditAnywhere, Category = "World|Spawn",
        meta = (ClampMin = "0.0"))
    float SpawnHeightMeters = 0.0f;

    UPROPERTY(EditAnywhere, Category = "World|Spawn",
        meta = (ClampMin = "10.0"))
    float SpawnRadiusMeters = 150.0f;

    UPROPERTY(EditAnywhere, Category = "World|Spawn",
        meta = (ClampMin = "10.0"))
    float SpawnTransitionMeters = 600.0f;

    // GENERATION STATUS

    UPROPERTY(VisibleAnywhere, Category = "World|Status")
    FString LastGenerationStatus;

    UPROPERTY(VisibleAnywhere, Category = "World|Status")
    float MinimumGeneratedHeight = 0.0f;

    UPROPERTY(VisibleAnywhere, Category = "World|Status")
    float MaximumGeneratedHeight = 0.0f;

    UPROPERTY(VisibleAnywhere, Category = "World|Status")
    int32 ClippedHeightSamples = 0;

    // EDITOR ACTIONS

    UFUNCTION(CallInEditor, Category = "World|Actions")
    void ValidateSettings();

    UFUNCTION(CallInEditor, Category = "World|Actions")
    void GeneratePreview();

    UFUNCTION(CallInEditor, Category = "World|Actions")
    void GenerateCompleteWorld();

    UFUNCTION(CallInEditor, Category = "World|Actions")
    void GenerateFlatHeightmap();

    float GetTerrainHeight(float X, float Y) const;

    ERWorldBiome GetBiome(float X, float Y) const;

private:

    float Noise(
        float X,
        float Y,
        float Frequency
    ) const;

    float FractalNoise(
        float X,
        float Y
    ) const;

    float RegionWeight(
        float X,
        float Y,
        float CenterX,
        float CenterY,
        float Radius
    ) const;

    float SmoothStep(
        float Edge0,
        float Edge1,
        float Value
    ) const;

    float GetIslandMask(
        float X,
        float Y
    ) const;

    float GetRiverMask(
        float X,
        float Y
    ) const;

    float ApplySpawnArea(
        float X,
        float Y,
        float HeightMeters
    ) const;

    uint16 EncodeHeight(
        float HeightMeters
    ) const;

    bool AreSettingsValid() const;

    bool ExportHeightmap(
        int32 Resolution,
        const FString& FileName,
        bool bFlat
    );
};
