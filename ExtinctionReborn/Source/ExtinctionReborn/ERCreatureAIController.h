
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"
#include "Subsystems/WorldSubsystem.h"
#include "ERCreatureAIController.generated.h"

class AERCreature;

UCLASS()
class EXTINCTIONREBORN_API AERCreatureAIController
    : public AAIController
{
    GENERATED_BODY()

public:

    AERCreatureAIController();

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float WanderRadius = 2500.0f;

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float AcceptanceRadius = 75.0f;

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float MinimumWaitTime = 2.0f;

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float MaximumWaitTime = 6.0f;

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float RestChance = 0.25f;

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float MinimumRestTime = 5.0f;

    UPROPERTY(EditAnywhere, Category = "ER|AI")
    float MaximumRestTime = 12.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|AI")
    FVector HomeLocation = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, Category = "ER|AI")
    FVector CurrentDestination = FVector::ZeroVector;

    void StartCreatureAI();

    void StopCreatureAI();

protected:

    virtual void OnPossess(APawn* InPawn) override;

    virtual void OnUnPossess() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    virtual void OnMoveCompleted(
        FAIRequestID RequestID,
        const FPathFollowingResult& Result
    ) override;

private:

    UPROPERTY()
    TObjectPtr<AERCreature> ControlledCreature;

    FTimerHandle RangeTimer;
    int32 RangeBand = -1;
    void UpdateWildlifeRange();
    FTimerHandle SenseTimer;
    bool bReacting = false;
    double NextHit = 0.;
    double NextPath = 0.;
    void SensePlayer();
    FTimerHandle DecisionTimer;
    FTimerHandle ProgressTimer;
    FAIRequestID ActiveRequest;
    FVector LastPosition = FVector::ZeroVector;
    int32 StalledSamples = 0;
    bool bHasArrived = false;

    void CheckProgress();

    bool bCreatureAIActive = false;

    bool bMoveInProgress = false;

    void ScheduleNextDecision(float Delay);

    void MakeCreatureDecision();

    void Wander();

    void Rest();

    void FinishRest();
};

UCLASS()
class UERPlacedWildlifeSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
    struct FDetail
    {
        int32 Band=-1;
        float Detour=0,Original=0,Until=0,Food=0,Water=0,Offset=0,YawOffset=0,Blocked=0;
        FVector Goal=FVector::ZeroVector,Home=FVector::ZeroVector;
        FName Task,Clip;
        TWeakObjectPtr<USkeletalMeshComponent> Target;
        TWeakObjectPtr<UAnimationAsset> Idle;
        bool Moving=false;
    };
    UPROPERTY(Transient) TMap<FString,TObjectPtr<class UAnimSequence>> Animations;
    void Simulate(float Dt,bool Decide);
    TWeakObjectPtr<AActor> River;
    TMap<TWeakObjectPtr<USkeletalMeshComponent>,FDetail> Details;
    float Wait=0;
public:
    bool DoesSupportWorldType(EWorldType::Type T) const override { return T==EWorldType::Game || T==EWorldType::PIE; }
    TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UERPlacedWildlifeSubsystem,STATGROUP_Tickables); }
    void Tick(float Delta) override;
};

