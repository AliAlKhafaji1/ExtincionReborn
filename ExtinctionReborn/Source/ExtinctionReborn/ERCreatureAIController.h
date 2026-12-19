
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"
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
