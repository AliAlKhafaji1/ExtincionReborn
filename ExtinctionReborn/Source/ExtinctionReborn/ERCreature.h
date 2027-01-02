
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ERProgression.h"
#include "ERCreature.generated.h"

class UAnimSequence;

UENUM(BlueprintType)
enum class EERCreatureType : uint8
{
    Dinosaur,
    Animal,
    Zombie
};

UENUM(BlueprintType)
enum class EERCreatureState : uint8
{
    Idle,
    Walking,
    Running,
    Resting,
    Sleeping
};

UCLASS()
class EXTINCTIONREBORN_API AERCreature : public ACharacter
{
    GENERATED_BODY()

public:

    AERCreature();
    FERCreatureNeeds Needs;
    bool bPreviewAgent = false;

    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, Category="ER|Flight")
    TObjectPtr<UAnimSequence> FlightClip;

    // Set on aquatic display actors with a local water envelope.
    UPROPERTY(EditAnywhere, Category="ER|Swimming")
    float SwimRadius = 0.f;

    UPROPERTY(EditAnywhere, Category="ER|Flight")
    TObjectPtr<UAnimSequence> LiftClip;
    UPROPERTY(EditAnywhere, Category="ER|Flight")
    TObjectPtr<UAnimSequence> GlideClip;
    UPROPERTY(EditAnywhere, Category="ER|Flight")
    TObjectPtr<UAnimSequence> LandingClip;

    // Creature identification

    UPROPERTY(EditAnywhere, Category = "ER|Creature")
    FName CreatureID = TEXT("Wolf");

    UPROPERTY(EditAnywhere, Category = "ER|Creature")
    bool bUseCreatureDatabase = true;

    UPROPERTY(EditAnywhere, Category = "ER|Creature")
    FString CreatureName = TEXT("Unknown Creature");

    UPROPERTY(EditAnywhere, Category = "ER|Creature")
    EERCreatureType CreatureType = EERCreatureType::Animal;

    UPROPERTY(VisibleAnywhere, Category = "ER|Creature")
    EERCreatureState CreatureState = EERCreatureState::Idle;

    // Health

    UPROPERTY(EditAnywhere, Category = "ER|Health")
    float MaxHealth = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Health")
    float Health = 100.0f;

    // Stamina

    UPROPERTY(EditAnywhere, Category = "ER|Stamina")
    float MaxStamina = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Stamina")
    float Stamina = 100.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Stamina")
    float StaminaDrainRate = 8.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Stamina")
    float StaminaRecoveryRate = 5.0f;

    // Movement

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float WalkSpeed = 180.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float RunSpeed = 450.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float MovementAcceleration = 350.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float MovementDeceleration = 400.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float TurnSpeed = 120.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Movement")
    float CurrentMovementSpeed = 0.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Movement")
    bool bIsRunning = false;

    // Optional in-place clips on the same skeleton as CharacterMesh0.
    UPROPERTY(EditAnywhere, Category = "ER|Locomotion")
    TObjectPtr<UAnimSequence> IdleAnimation;

    UPROPERTY(EditAnywhere, Category = "ER|Locomotion")
    TObjectPtr<UAnimSequence> WalkAnimation;

    UPROPERTY(EditAnywhere, Category = "ER|Locomotion")
    TObjectPtr<UAnimSequence> RunAnimation;

    UPROPERTY(EditAnywhere, Category = "ER|Locomotion", meta = (ClampMin = "1"))
    float RunClipSpeed = 550.f;

    // Ground speed in cm/s at playback rate 1, including the placed mesh scale.
    // Zero retains the existing speed mapping for other creatures.
    UPROPERTY(EditAnywhere, Category = "ER|Locomotion", meta = (ClampMin = "0"))
    float WalkClipSpeed = 0.f;

    // Behaviour information

    UPROPERTY(VisibleAnywhere, Category = "ER|Behaviour")
    bool bSocialCreature = false;

    UPROPERTY(VisibleAnywhere, Category = "ER|Behaviour")
    bool bNocturnalCreature = false;

    // Database functions

    bool LoadCreatureProfile();

    bool SetCreatureID(FName NewCreatureID);

    // Creature functions

    void StartRunning();

    void StopRunning();

    void StartResting();

    void StartSleeping();

    void WakeUp();

    void RestoreHealth(float Amount);
    bool IsPredatory() const;

    bool IsAlive() const;

    bool CanRun() const;

    float GetHealthPercent() const;

    float GetStaminaPercent() const;

protected:

    virtual void BeginPlay() override;

private:

    FVector FlightOrigin = FVector::ZeroVector;
    float FlightTime = 0.f;
    float FlightSign = 1.f;
    float LastFlightTurn = -5.f;
    void TickFlight(float Seconds);
    void TickSwimming(float Seconds);

    void InitializeCreature();

    void UpdateLocomotion();

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> ActiveClip;

    void UpdateCreatureMovement();

    void UpdateCreatureStamina(float DeltaTime);

    void UpdateCreatureState();
};
