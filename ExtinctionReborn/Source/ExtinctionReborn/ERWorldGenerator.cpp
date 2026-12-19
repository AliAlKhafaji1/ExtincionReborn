
#include "ERWorldGenerator.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Async/ParallelFor.h"

#if WITH_EDITOR
#include "Misc/ScopedSlowTask.h"
#endif

AERWorldGenerator::AERWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
    bIsEditorOnlyActor = true;

    LastGenerationStatus =
        TEXT("World Generator V2 Ready");
}

// ========================================
// SMOOTH TRANSITIONS
// ========================================

float AERWorldGenerator::SmoothStep(
    float Edge0,
    float Edge1,
    float Value
) const
{
    const float Range =
        FMath::Max(Edge1 - Edge0, 0.000001f);

    const float T = FMath::Clamp(
        (Value - Edge0) / Range,
        0.0f,
        1.0f
    );

    return T * T * (3.0f - 2.0f * T);
}

// ========================================
// PROCEDURAL NOISE
// ========================================

float AERWorldGenerator::Noise(
    float X,
    float Y,
    float Frequency
) const
{
    const float SeedOffset =
        static_cast<float>(WorldSeed % 100000)
        * 0.137f;

    return FMath::PerlinNoise2D(
        FVector2D(
            X * Frequency + SeedOffset,
            Y * Frequency + SeedOffset * 0.73f
        )
    );
}

float AERWorldGenerator::FractalNoise(
    float X,
    float Y
) const
{
    float Result = 0.0f;
    float Amplitude = 1.0f;
    float Frequency = 3.0f;
    float TotalAmplitude = 0.0f;

    for (int32 Octave = 0; Octave < 6; ++Octave)
    {
        Result += Noise(
            X, Y, Frequency
        ) * Amplitude;

        TotalAmplitude += Amplitude;

        Frequency *= 2.0f;
        Amplitude *= 0.5f;
    }

    return Result / TotalAmplitude;
}

// ========================================
// REGION WEIGHTS
// ========================================

float AERWorldGenerator::RegionWeight(
    float X,
    float Y,
    float CenterX,
    float CenterY,
    float Radius
) const
{
    const float DX = X - CenterX;
    const float DY = Y - CenterY;

    const float Distance =
        FMath::Sqrt(DX * DX + DY * DY);

    return 1.0f - SmoothStep(
        0.0f,
        Radius,
        Distance
    );
}

// ========================================
// ISLAND AND COASTLINE
// ========================================

float AERWorldGenerator::GetIslandMask(
    float X,
    float Y
) const
{
    const float DX = (X - 0.49f) / 0.46f;
    const float DY = (Y - 0.47f) / 0.45f;

    const float Distance =
        FMath::Sqrt(DX * DX + DY * DY);

    const float CoastNoise =
        Noise(X, Y, 8.0f) * 0.10f +
        Noise(X, Y, 20.0f) * 0.035f;

    const float MainIsland =
        1.0f - Distance + CoastNoise;

    const float IslandA =
        RegionWeight(
            X, Y,
            0.78f, 0.89f,
            0.075f
        ) - 0.18f;

    const float IslandB =
        RegionWeight(
            X, Y,
            0.90f, 0.79f,
            0.055f
        ) - 0.22f;

    return FMath::Max(
        MainIsland,
        FMath::Max(IslandA, IslandB)
    );
}

// ========================================
// BIOMES
// ========================================

ERWorldBiome AERWorldGenerator::GetBiome(
    float X,
    float Y
) const
{
    const float Offset =
        Noise(X, Y, 9.0f) * 0.035f;

    X += Offset;
    Y += Offset;

    if (Y < 0.33f && X > 0.73f)
        return ERWorldBiome::VolcanicZone;

    if (Y < 0.28f && X > 0.23f)
        return ERWorldBiome::Frostlands;

    if (Y > 0.72f && X > 0.46f)
        return ERWorldBiome::SouthCoast;

    if (Y > 0.57f && X < 0.48f)
        return ERWorldBiome::PrimalJungle;

    if (X > 0.73f)
        return ERWorldBiome::Badlands;

    if (X > 0.47f && Y > 0.35f)
        return ERWorldBiome::LostCity;

    return ERWorldBiome::PineValley;
}

// ========================================
// RIVERS
// ========================================

float AERWorldGenerator::GetRiverMask(
    float X,
    float Y
) const
{
    const float RiverX =
        0.40f +
        FMath::Sin(Y * 11.0f) * 0.045f +
        Noise(0.5f, Y, 7.0f) * 0.025f;

    const float Distance =
        FMath::Abs(X - RiverX);

    const float Width =
        FMath::Max(RiverWidth, 0.001f);

    const float Channel =
        1.0f - SmoothStep(
            0.0f,
            Width,
            Distance
        );

    const float StartFade =
        SmoothStep(0.12f, 0.24f, Y);

    const float EndFade =
        1.0f - SmoothStep(
            0.86f, 0.98f, Y
        );

    return Channel * StartFade * EndFade;
}

// ========================================
// FLAT SPAWN AREA
// ========================================

float AERWorldGenerator::ApplySpawnArea(
    float X,
    float Y,
    float HeightMeters
) const
{
    if (!bCreateFlatSpawnArea)
    {
        return HeightMeters;
    }

    const float WorldMeters =
        WorldSizeKM * 1000.0f;

    const float DX =
        (X - SpawnCenterX) * WorldMeters;

    const float DY =
        (Y - SpawnCenterY) * WorldMeters;

    const float Distance =
        FMath::Sqrt(DX * DX + DY * DY);

    const float Blend = SmoothStep(
        SpawnRadiusMeters,
        SpawnRadiusMeters +
        SpawnTransitionMeters,
        Distance
    );

    return FMath::Lerp(
        SpawnHeightMeters,
        HeightMeters,
        Blend
    );
}

// ========================================
// COMPLETE TERRAIN GENERATION
// ========================================

float AERWorldGenerator::GetTerrainHeight(
    float X,
    float Y
) const
{
    const float IslandMask =
        GetIslandMask(X, Y);

    const float BaseNoise =
        FractalNoise(X, Y);

    if (IslandMask <= 0.0f)
    {
        const float OceanBlend =
            SmoothStep(
                0.0f,
                0.40f,
                -IslandMask
            );

        return ApplySpawnArea(
            X,
            Y,
            -SeaDepth * OceanBlend
        );
    }

    const float CoastBlend =
        SmoothStep(
            0.0f,
            0.15f,
            IslandMask
        );

    const float FrostWeight =
        RegionWeight(
            X, Y,
            0.48f, 0.18f,
            0.31f
        );

    const float PineWeight =
        RegionWeight(
            X, Y,
            0.25f, 0.38f,
            0.32f
        );

    const float JungleWeight =
        RegionWeight(
            X, Y,
            0.25f, 0.72f,
            0.29f
        );

    const float BadlandsWeight =
        RegionWeight(
            X, Y,
            0.80f, 0.48f,
            0.26f
        );

    const float CityWeight =
        RegionWeight(
            X, Y,
            0.61f, 0.53f,
            0.23f
        );

    const float RidgeNoise =
        1.0f - FMath::Abs(
            Noise(X, Y, 18.0f)
        );

    const float MountainRidges =
        RidgeNoise * RidgeNoise;

    float Height = 20.0f;

    Height += BaseNoise * TerrainDetail;

    // FROSTLANDS

    Height += FrostWeight *
        FrostlandsHeight *
        (0.25f + MountainRidges * 0.75f);

    // PINE VALLEY

    Height += PineWeight *
        PineValleyHeight *
        (0.45f + BaseNoise * 0.40f);

    // PRIMAL JUNGLE

    Height += JungleWeight *
        JungleHeight *
        (0.40f + BaseNoise * 0.40f);

    // BADLANDS

    const float CanyonNoise =
        FMath::Abs(
            Noise(X, Y, 24.0f)
        );

    Height += BadlandsWeight *
        BadlandsHeight *
        (0.25f + CanyonNoise * 0.75f);

    // VOLCANIC ZONE

    const float VolcanoDX =
        X - 0.77f;

    const float VolcanoDY =
        Y - 0.22f;

    const float VolcanoDistance =
        FMath::Sqrt(
            VolcanoDX * VolcanoDX +
            VolcanoDY * VolcanoDY
        );

    const float VolcanoCone =
        1.0f - SmoothStep(
            0.0f,
            0.115f,
            VolcanoDistance
        );

    const float Crater =
        1.0f - SmoothStep(
            0.0f,
            0.025f,
            VolcanoDistance
        );

    Height += VolcanoCone *
        VolcanoHeight;

    Height -= Crater *
        VolcanoHeight * 0.65f;

    // LOST CITY

    Height = FMath::Lerp(
        Height,
        25.0f + BaseNoise * 5.0f,
        CityWeight
    );

    // RIVER CHANNEL

    const float RiverMask =
        GetRiverMask(X, Y);

    const float RiverFloor =
        FMath::Lerp(
            65.0f,
            -RiverDepth,
            FMath::Clamp(
                Y, 0.0f, 1.0f
            )
        );

    Height = FMath::Lerp(
        Height,
        FMath::Min(Height, RiverFloor),
        RiverMask
    );

    // LAKE

    const float LakeDistance =
        FVector2D(
            X - 0.37f,
            Y - 0.42f
        ).Size();

    const float LakeMask =
        1.0f - SmoothStep(
            0.018f,
            0.055f,
            LakeDistance
        );

    Height = FMath::Lerp(
        Height,
        FMath::Min(Height, 5.0f),
        LakeMask
    );

    // SOUTH COAST

    Height *= CoastBlend;

    // SPAWN AREA IS APPLIED LAST

    Height = ApplySpawnArea(
        X,
        Y,
        Height
    );

    return Height;
}

// ========================================
// UNREAL LANDSCAPE HEIGHT ENCODING
// ========================================

uint16 AERWorldGenerator::EncodeHeight(
    float HeightMeters
) const
{
    const float SafeZScale =
        FMath::Max(
            LandscapeZScale,
            1.0f
        );

    const float Encoded =
        32768.0f +
        (HeightMeters * 12800.0f)
        / SafeZScale;

    return static_cast<uint16>(
        FMath::RoundToInt(
            FMath::Clamp(
                Encoded,
                0.0f,
                65535.0f
            )
        )
        );
}

// ========================================
// SETTINGS VALIDATION
// ========================================

bool AERWorldGenerator::AreSettingsValid() const
{
    if (HeightmapResolution != 8129)
        return false;

    if (!FMath::IsNearlyEqual(
        WorldSizeKM, 16.0f
    ))
        return false;

    const float Values[] =
    {
        LandscapeZScale,
        TerrainDetail,
        FrostlandsHeight,
        VolcanoHeight,
        PineValleyHeight,
        BadlandsHeight,
        JungleHeight,
        SeaDepth,
        RiverDepth,
        RiverWidth,
        SpawnCenterX,
        SpawnCenterY,
        SpawnHeightMeters,
        SpawnRadiusMeters,
        SpawnTransitionMeters
    };

    for (float Value : Values)
    {
        if (!FMath::IsFinite(Value))
            return false;
    }

    if (LandscapeZScale < 1.0f)
        return false;

    if (TerrainDetail < 0.0f ||
        FrostlandsHeight < 0.0f ||
        VolcanoHeight < 0.0f ||
        PineValleyHeight < 0.0f ||
        BadlandsHeight < 0.0f ||
        JungleHeight < 0.0f ||
        SeaDepth < 0.0f ||
        RiverDepth < 0.0f ||
        RiverWidth <= 0.0f)
    {
        return false;
    }

    if (SpawnCenterX < 0.0f ||
        SpawnCenterX > 1.0f ||
        SpawnCenterY < 0.0f ||
        SpawnCenterY > 1.0f ||
        SpawnRadiusMeters <= 0.0f ||
        SpawnTransitionMeters <= 0.0f)
    {
        return false;
    }

    return true;
}

void AERWorldGenerator::ValidateSettings()
{
    LastGenerationStatus =
        AreSettingsValid()
        ? TEXT("Generator settings valid.")
        : TEXT("Invalid generator settings.");

    UE_LOG(
        LogTemp,
        Display,
        TEXT("ERWorldGenerator: %s"),
        *LastGenerationStatus
    );
}

// ========================================
// HEIGHTMAP EXPORT AND VALIDATION
// ========================================

bool AERWorldGenerator::ExportHeightmap(
    int32 Resolution,
    const FString& FileName,
    bool bFlat
)
{
#if WITH_EDITOR

    if (!AreSettingsValid() ||
        Resolution < 2 ||
        Resolution > 8129)
    {
        LastGenerationStatus =
            TEXT("Invalid export settings.");

        return false;
    }

    MinimumGeneratedHeight = 0.0f;
    MaximumGeneratedHeight = 0.0f;
    ClippedHeightSamples = 0;

    const int32 PixelCount =
        Resolution * Resolution;

    TArray<uint8> RawData;

    RawData.SetNumUninitialized(
        PixelCount * 2
    );

    TArray<float> RowMinimums;
    TArray<float> RowMaximums;
    TArray<int32> RowClipped;

    RowMinimums.SetNum(Resolution);
    RowMaximums.SetNum(Resolution);
    RowClipped.SetNumZeroed(Resolution);

    const float MinAllowedHeight =
        -32768.0f *
        LandscapeZScale / 12800.0f;

    const float MaxAllowedHeight =
        32767.0f *
        LandscapeZScale / 12800.0f;

    FScopedSlowTask Progress(
        static_cast<float>(Resolution),
        FText::FromString(
            TEXT("Generating and validating terrain...")
        )
    );

    Progress.MakeDialog(true);

    constexpr int32 BatchSize = 32;

    for (
        int32 StartRow = 0;
        StartRow < Resolution;
        StartRow += BatchSize
        )
    {
        if (Progress.ShouldCancel())
        {
            LastGenerationStatus =
                TEXT("Generation cancelled.");

            return false;
        }

        const int32 RowCount =
            FMath::Min(
                BatchSize,
                Resolution - StartRow
            );

        Progress.EnterProgressFrame(
            static_cast<float>(RowCount)
        );

        ParallelFor(
            RowCount,
            [&](int32 LocalRow)
            {
                const int32 Y =
                    StartRow + LocalRow;

                const float NormalizedY =
                    static_cast<float>(Y) /
                    static_cast<float>(
                        Resolution - 1
                        );

                float LocalMin =
                    TNumericLimits<float>::Max();

                float LocalMax =
                    -TNumericLimits<float>::Max();

                int32 LocalClipped = 0;

                for (
                    int32 X = 0;
                    X < Resolution;
                    ++X
                    )
                {
                    const float NormalizedX =
                        static_cast<float>(X) /
                        static_cast<float>(
                            Resolution - 1
                            );

                    float Height =
                        bFlat
                        ? 0.0f
                        : GetTerrainHeight(
                            NormalizedX,
                            NormalizedY
                        );

                    if (!FMath::IsFinite(Height))
                    {
                        ++LocalClipped;
                        Height = 0.0f;
                    }
                    else if (
                        Height < MinAllowedHeight ||
                        Height > MaxAllowedHeight
                        )
                    {
                        ++LocalClipped;
                    }

                    LocalMin =
                        FMath::Min(
                            LocalMin, Height
                        );

                    LocalMax =
                        FMath::Max(
                            LocalMax, Height
                        );

                    const uint16 Value =
                        EncodeHeight(Height);

                    const int32 Index =
                        (Y * Resolution + X) * 2;

                    RawData[Index] =
                        static_cast<uint8>(
                            Value & 0xFF
                            );

                    RawData[Index + 1] =
                        static_cast<uint8>(
                            (Value >> 8) & 0xFF
                            );
                }

                RowMinimums[Y] = LocalMin;
                RowMaximums[Y] = LocalMax;
                RowClipped[Y] = LocalClipped;
            }
        );
    }

    MinimumGeneratedHeight =
        TNumericLimits<float>::Max();

    MaximumGeneratedHeight =
        -TNumericLimits<float>::Max();

    for (
        int32 Y = 0;
        Y < Resolution;
        ++Y
        )
    {
        MinimumGeneratedHeight =
            FMath::Min(
                MinimumGeneratedHeight,
                RowMinimums[Y]
            );

        MaximumGeneratedHeight =
            FMath::Max(
                MaximumGeneratedHeight,
                RowMaximums[Y]
            );

        ClippedHeightSamples +=
            RowClipped[Y];
    }

    if (ClippedHeightSamples > 0)
    {
        LastGenerationStatus =
            FString::Printf(
                TEXT("Export blocked: %d invalid or out-of-range samples."),
                ClippedHeightSamples
            );

        UE_LOG(
            LogTemp,
            Error,
            TEXT("%s"),
            *LastGenerationStatus
        );

        return false;
    }

    const FString Directory =
        FPaths::Combine(
            FPaths::ProjectSavedDir(),
            TEXT("ERWorldGenerator")
        );

    IFileManager::Get().MakeDirectory(
        *Directory,
        true
    );

    const FString FullPath =
        FPaths::ConvertRelativePathToFull(
            FPaths::Combine(
                Directory,
                FileName
            )
        );

    const bool bSaved =
        FFileHelper::SaveArrayToFile(
            RawData,
            *FullPath
        );

    const int64 ExpectedBytes =
        static_cast<int64>(Resolution) *
        Resolution * 2;

    const int64 ActualBytes =
        IFileManager::Get().FileSize(
            *FullPath
        );

    if (!bSaved ||
        ActualBytes != ExpectedBytes)
    {
        LastGenerationStatus =
            TEXT("Heightmap export failed.");

        return false;
    }

    LastGenerationStatus =
        FString::Printf(
            TEXT("Generated: %s | Min: %.2f m | Max: %.2f m | Invalid: %d"),
            *FullPath,
            MinimumGeneratedHeight,
            MaximumGeneratedHeight,
            ClippedHeightSamples
        );

    UE_LOG(
        LogTemp,
        Display,
        TEXT("%s"),
        *LastGenerationStatus
    );

    return true;

#else

    return false;

#endif
}

// ========================================
// EDITOR BUTTONS
// ========================================

void AERWorldGenerator::GeneratePreview()
{
    ExportHeightmap(
        1017,
        TEXT("ER_World_V2_Preview_1017.r16"),
        false
    );
}

void AERWorldGenerator::GenerateCompleteWorld()
{
    ExportHeightmap(
        HeightmapResolution,
        TEXT("ER_World_V2_8129.r16"),
        false
    );
}

void AERWorldGenerator::GenerateFlatHeightmap()
{
    ExportHeightmap(
        HeightmapResolution,
        TEXT("ER_Flat_V2_8129.r16"),
        true
    );
}
