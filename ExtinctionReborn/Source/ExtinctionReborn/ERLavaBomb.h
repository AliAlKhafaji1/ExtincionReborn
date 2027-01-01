#pragma once
#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "GameFramework/Actor.h"
#include "ERLavaBomb.generated.h"

UCLASS()
class UERVolcanoShake final : public UCameraModifier
{
    GENERATED_BODY()
public:
    float Strength=0;
    bool ModifyCamera(float DeltaTime,FMinimalViewInfo& POV) override;
};

UCLASS(NotBlueprintable)
class AERLavaBomb final : public AActor
{
    GENERATED_BODY()
public:
    AERLavaBomb();
    bool bMeteor59=false;
    void Launch(FVector Speed,float RadiusCm,int32 Seed);
    void Tick(float Dt) override;
    static void Shock(UWorld* W,FVector At,bool Impact);
    static float BlastDamage(float Distance);
private:
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Rock;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Smoke;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Flame;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Chips;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Heat;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;
    FVector Velocity=FVector::ZeroVector;
    FVector Normal=FVector::UpVector;
    FVector LaunchPoint=FVector::ZeroVector;
    FVector InitialSpeed=FVector::ZeroVector;
    double Age=0,SinceHit=-1,VisualTime=0;
    float Radius=165;
    int32 Number=0;
    void Impact(const FHitResult& Hit);
    void DrawEffects();
};
