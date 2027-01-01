#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ERGroundGrassSubsystem.generated.h"

UCLASS()
class EXTINCTIONREBORN_API UERGroundGrassSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    bool IsTickableInEditor() const override { return true; }
    bool DoesSupportWorldType(EWorldType::Type T) const override
    { return T==EWorldType::Editor || T==EWorldType::PIE || T==EWorldType::Game; }
    TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UERGroundGrassSubsystem,STATGROUP_Tickables); }
    void Tick(float DeltaTime) override;
    void Deinitialize() override;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Tiles;
    UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMesh>> Grass;
    UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> GrassMaterials;
    struct FGrassBand
    {
        TMap<FIntPoint,int32> Active;
        TMap<FIntPoint,double> Retry;
        FVector LastEye = FVector(0,0,-1.e9);
        FIntPoint LastCell = FIntPoint(MAX_int32, MAX_int32);
        double NextScan = 0;
    };
    FGrassBand Bands[3];
    TArray<int32> Free;
    bool Started=false;
};


