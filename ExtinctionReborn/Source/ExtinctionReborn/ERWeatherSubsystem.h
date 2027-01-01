#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ERWeatherSubsystem.generated.h"

UCLASS()
class UERWeatherSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    bool Ready=false;
    float Temperature=20, Wet=0;
    float Soil61=.48f, Snow61=0, Dry61=0;
    FVector Fire61=FVector::ZeroVector;
    float Burn61=0;
    void Nature61(float Dt,int Mode,const FVector& Eye);
    float Scan61=0,Step61=0,Water61=0,Slide61=0,Scour61=0,Heat61=0;
    int32 Report61=-1;
    TMap<TWeakObjectPtr<AActor>,TWeakObjectPtr<AActor>> Fires61;
    float Spread61=0;
    float Season61=0;
    void Ignite61(AActor* Tree);
    TMap<TWeakObjectPtr<AActor>,FVector> Sites61;

    virtual bool DoesSupportWorldType(EWorldType::Type T) const override { return T==EWorldType::Game || T==EWorldType::PIE; }
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UERWeatherSubsystem,STATGROUP_Tickables); }
    virtual void Tick(float Dt) override;
private:
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> FX;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Sea;
    UPROPERTY(Transient) TObjectPtr<class APostProcessVolume> Volume;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Thunder;
    float Levels[6]={};
    friend class USWSession;
    float Timer=0, Roll=0, Bolt=0, Delay=-1, SoundTime=0, Surge=0, Retry=0, Cover=0, Flash=0;
    bool Sheltered=false;
};
