#include "ERSurvivalComponent.h"
#include "ERCharacter.h"


#include "ERWeatherSubsystem.h"
#include "ERInventoryComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"

float UERInventoryComponent::CampfireWarmth() const
{
    const auto* Pit=Deployed.FindRef(TEXT("Campfire")).Get();
    if (!Pit || !GetOwner()) return 0.f;
    const double Distance=FVector::Dist(Pit->GetActorLocation(),GetOwner()->GetActorLocation());
    return 16.f*FMath::Clamp((500.f-float(Distance))/350.f,0.f,1.f);
}

namespace ERWeather
{
    static TAutoConsoleVariable<float> Outside(TEXT("er.Weather.Celsius"),20.f,TEXT("Outdoor temperature"));
    static TAutoConsoleVariable<float> Rain(TEXT("er.Weather.Rain"),0.f,TEXT("Rain intensity 0..1"));
}
#include "GameFramework/PhysicsVolume.h"

void UERSurvivalComponent::ApplyWeather(float Celsius,float Rain)
{
    if (!FMath::IsFinite(Celsius) || !FMath::IsFinite(Rain)) return;
    AmbientCelsius=FMath::Clamp(Celsius,-80.f,60.f);
    RainIntensity=FMath::Clamp(Rain,0.f,1.f);
}

void UERSurvivalComponent::UpdateAir(float Seconds,bool Submerged,bool Equipped)
{
    if (Seconds<=0.f) return;
    bUnderwater=Submerged;
    bUsingTank=Submerged && Equipped;
    if (!Submerged)
    {
        AirSeconds=FMath::Min(45.f,AirSeconds+Seconds*9.f);
        return;
    }
    const float Rate=Equipped ? .25f : 1.f;
    const float Exhausted=FMath::Max(0.f,Seconds-AirSeconds/Rate);
    AirSeconds=FMath::Max(0.f,AirSeconds-Seconds*Rate);
    if (Exhausted>0.f) TakeSurvivalDamage(Exhausted*5.f);
}


UERSurvivalComponent::UERSurvivalComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UERSurvivalComponent::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log,
        TEXT("SurvivalWorld - Survival System Started"));
}

void UERSurvivalComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(
        DeltaTime,
        TickType,
        ThisTickFunction
    );

    if (!IsAlive())
    {
        return;
    }

    float TargetC=ERWeather::Outside.GetValueOnGameThread();
    float TargetRain=ERWeather::Rain.GetValueOnGameThread();
    if (const auto* Climate=GetWorld()->GetSubsystem<UERWeatherSubsystem>(); Climate && Climate->Ready)
    {
        if (!(ERWeather::Outside->GetFlags() & ECVF_SetByMask)) TargetC=Climate->Temperature;
        if (!(ERWeather::Rain->GetFlags() & ECVF_SetByMask)) TargetRain=Climate->Wet;
    }
    ApplyWeather(FMath::FInterpConstantTo(AmbientCelsius,TargetC,DeltaTime,2.f),
        FMath::FInterpConstantTo(RainIntensity,TargetRain,DeltaTime,.2f));
    if (const APawn* Pawn=Cast<APawn>(GetOwner()))
    {
        const auto* Volume=Pawn->GetPhysicsVolume();
        const bool Wet=Volume && Volume->bWaterVolume && Volume->EncompassesPoint(Pawn->GetPawnViewLocation());
        const auto* Gear=Wet ? Pawn->FindComponentByClass<UERInventoryComponent>() : nullptr;
        UpdateAir(DeltaTime,Wet,Gear && Gear->Clothing.FindRef(TEXT("Face"))==TEXT("DiveMask")
            && Gear->Clothing.FindRef(TEXT("Air"))==TEXT("DiveTank"));
    }
    if (AmbientCelsius<8.f || RainIntensity>0.f)
    {
        const auto* Bag=GetOwner()->FindComponentByClass<UERInventoryComponent>();
        const float Loss=Exposure(AmbientCelsius+(Bag?Bag->CampfireWarmth():0.f),RainIntensity,Bag?Bag->ColdProtection():0,Bag?Bag->RainProtection():0);
        if (Loss>0) TakeSurvivalDamage(Loss*DeltaTime);
    }
    UpdateSurvival(DeltaTime);
    UpdateStamina(DeltaTime);
}

// SURVIVAL SYSTEM

static int32 ERTraining63(AActor* Owner,int32 Index)
{
    const auto* Player=Cast<AERCharacter>(Owner);
    return Player?Player->Training63[Index]:0;
}

void UERSurvivalComponent::UpdateSurvival(float DeltaTime)
{
    Hunger = FMath::Clamp(
        Hunger - HungerDrain * DeltaTime * (1.f - .03f * ERTraining63(GetOwner(),1)),
        0.0f,
        100.0f
    );

    Thirst = FMath::Clamp(
        Thirst - ThirstDrain * DeltaTime * (1.f - .03f * ERTraining63(GetOwner(),2)),
        0.0f,
        100.0f
    );

    if (Hunger <= 0.0f || Thirst <= 0.0f)
    {
        TakeSurvivalDamage(HealthDrain * DeltaTime);
    }
}

// STAMINA SYSTEM

void UERSurvivalComponent::UpdateStamina(float DeltaTime)
{
    if (bIsSprinting)
    {
        const auto* Bag = GetOwner() ? GetOwner()->FindComponentByClass<UERInventoryComponent>() : nullptr;
        const float Cost = Bag && Bag->HasBoots() ? .85f : 1.f;
        Stamina = FMath::Clamp(
            Stamina - StaminaDrain * Cost * DeltaTime,
            0.0f,
            100.0f
        );
    }
    else
    {
        Stamina = FMath::Clamp(
            Stamina + StaminaRecovery * DeltaTime * (1.f + .03f * ERTraining63(GetOwner(),0)),
            0.0f,
            100.0f
        );
    }
}

void UERSurvivalComponent::SetSprinting(bool bNewSprinting)
{
    bIsSprinting = bNewSprinting && CanSprint();
}

bool UERSurvivalComponent::CanSprint() const
{
    return Stamina > 0.0f && IsAlive();
}

// FOOD

void UERSurvivalComponent::Eat(float Amount)
{
    Hunger = FMath::Clamp(
        Hunger + FMath::Max(Amount, 0.0f),
        0.0f,
        100.0f
    );
}

// WATER

void UERSurvivalComponent::Drink(float Amount)
{
    Thirst = FMath::Clamp(
        Thirst + FMath::Max(Amount, 0.0f),
        0.0f,
        100.0f
    );
}

// HEALTH

void UERSurvivalComponent::Heal(float Amount)
{
    Health = FMath::Clamp(
        Health + FMath::Max(Amount, 0.0f),
        0.0f,
        100.0f
    );
}

void UERSurvivalComponent::TakeSurvivalDamage(float Amount)
{
    Health = FMath::Clamp(
        Health - FMath::Max(Amount, 0.0f),
        0.0f,
        100.0f
    );
}

bool UERSurvivalComponent::IsAlive() const
{
    return Health > 0.0f;
}

bool UERSurvivalComponent::TryCreatureDamage(float Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !GetWorld() || !IsAlive() || Amount <= 0.f)
        return false;
    const double Now = GetWorld()->GetTimeSeconds();
    if (Now < NextCreatureDamageTime) return false;
    NextCreatureDamageTime = Now + 1.25;
    TakeSurvivalDamage(Amount);
    return true;
}


float UERSurvivalComponent::Exposure(float Degrees,float Rain,int32 ColdGuard,int32 RainGuard)
{
    const float Damp=FMath::Clamp(Rain,0.f,1.f)*(1.f-FMath::Clamp(RainGuard,0,100)*.01f);
    const float Chill=8.f-Degrees+6.f*Damp-FMath::Clamp(ColdGuard,0,100)*.35f;
    return FMath::Clamp(Chill*.025f,0.f,2.f);
}
