#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ERGameMode.generated.h"

UCLASS()
class EXTINCTIONREBORN_API AERGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:

    AERGameMode();
    UPROPERTY() TObjectPtr<class UStaticMesh> CreekBank;
    UPROPERTY() TObjectPtr<class UStaticMesh> CreekFlow;
    UPROPERTY() TObjectPtr<class UStaticMesh> FallenWood;
    float NightBlend=0.f;
    FTimerHandle SkyTimer;
    void BeginDayCycle();
#if !UE_BUILD_SHIPPING
    void StartWildlifePreview();
private:
    FTimerHandle PreviewTimer;
    int32 PreviewAttempts = 0;
    int32 PreviewCount = 0;
    void TrySpawnPreview();
#endif

protected:

    struct FDriftIsland
    {
        TWeakObjectPtr<AActor> Actor;
        FVector Origin;
        int32 Index;
    };
    TArray<FDriftIsland> Islands;
    double DriftTime = 0;
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
};

