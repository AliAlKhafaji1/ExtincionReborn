
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ERSurvivalComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class EXTINCTIONREBORN_API UERSurvivalComponent : public UActorComponent
{
    GENERATED_BODY()

public:

    UERSurvivalComponent();

    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction
    ) override;

    // SURVIVAL STATS

    UPROPERTY(VisibleAnywhere, Category = "ER|Survival")
    float Health = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Survival")
    float Hunger = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Survival")
    float Thirst = 100.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Survival")
    float Stamina = 100.0f;

    // SETTINGS

    UPROPERTY(EditAnywhere, Category = "ER|Settings")
    float HungerDrain = 0.05f;

    UPROPERTY(EditAnywhere, Category = "ER|Settings")
    float ThirstDrain = 0.08f;

    UPROPERTY(EditAnywhere, Category = "ER|Settings")
    float StaminaDrain = 12.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Settings")
    float StaminaRecovery = 8.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Settings")
    float HealthDrain = 2.0f;

    // FUNCTIONS

    float AmbientCelsius=20.f;
    float AirSeconds=45.f;
    bool bUnderwater=false;
    bool bUsingTank=false;
    void ApplyWeather(float Celsius,float Rain);
    void UpdateAir(float Seconds,bool Submerged,bool Equipped);
    float RainIntensity=0.f;
    static float Exposure(float Degrees,float Rain,int32 ColdGuard,int32 RainGuard);
    void SetSprinting(bool bNewSprinting);

    bool CanSprint() const;

    void Eat(float Amount);

    void Drink(float Amount);

    void Heal(float Amount);

    void TakeSurvivalDamage(float Amount);

    bool TryCreatureDamage(float Amount);

    bool IsAlive() const;

protected:

    virtual void BeginPlay() override;

private:

    double NextCreatureDamageTime = 0.0;

    bool bIsSprinting = false;

    void UpdateSurvival(float DeltaTime);

    void UpdateStamina(float DeltaTime);
};
