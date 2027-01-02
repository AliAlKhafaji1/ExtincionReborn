#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Containers/Ticker.h"
#include "ERSeaCycle.h"
#include "ERVolcanicVent.generated.h"

UCLASS()
class EXTINCTIONREBORN_API AERVolcanicVent : public AActor
{
    GENERATED_BODY()
public:
    AERVolcanicVent();
    FERSeaCycle SeaState;
    bool IsErupting() const { return Eruption(Seconds)>.1; }
    void Tick(float DeltaSeconds) override;
#if WITH_EDITOR
    void PostRegisterAllComponents() override;
    void PostUnregisterAllComponents() override;
    FTSTicker::FDelegateHandle EditorTicker;
#endif
    static double HeatRate(const FVector& LocalMetres, double Pulse);
    static double Eruption(double Seconds);
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UInstancedStaticMeshComponent> Ash;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UInstancedStaticMeshComponent> Cinders;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UPointLightComponent> Glow;
#if WITH_EDITORONLY_DATA
    // The animation must never edit serialized World Partition instances.
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UInstancedStaticMeshComponent> PreviewAsh;
    UPROPERTY(Transient, DuplicateTransient) TObjectPtr<UInstancedStaticMeshComponent> PreviewCinders;
#endif
    double Seconds=0;
    double Timer=0;
    int32 LastBomb=-1;
    TWeakObjectPtr<AActor> Crater53;
    UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> Raft53;
    void UpdateSea(double Dt);
    void UpdatePlume(FVector Eye,double Pulse);
};



