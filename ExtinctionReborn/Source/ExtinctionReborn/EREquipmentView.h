#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EREquipmentView.generated.h"

class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UERInventoryComponent;

UCLASS()
class UEREquipmentView : public UActorComponent
{
    GENERATED_BODY()
public:
    void Sync(UERInventoryComponent* Bag,bool First);
    void PlayPickup(bool First);
    void PlayGather(bool First,bool Side=false);
    UTextureRenderTarget2D* Inspect(FName Id,bool Character,float Step);
    void HideInspection();
    void HideItemInspection();
    // Native cosmetic choices; empty label means no compatible variants are installed.
    FString AppearanceLabel(int32 Slot) const;
    bool CycleAppearance(int32 Slot);

private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Held;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Arms;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Outfit;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> PersonCamera;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> PersonDisplay;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> PersonOutfit;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Display;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> ItemTarget;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> PersonTarget;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Fill;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Rim;
    UPROPERTY() TObjectPtr<class UPointLightComponent> PersonFill;
    UPROPERTY() TMap<FName,TObjectPtr<class UAnimSequence>> Motions;
    FName BodyMotion, ArmMotion, PreviousGait;
    bool WasLow=false;
    double EquippedAt=0.;
    bool SideStrike=false, BodyBusy=false, ArmBusy=false;
    FName Current;
    FName DisplayId;
    bool bFirst=false;
    bool bReady=false;
    float ItemAngle=0;
    float PersonAngle=0;
    TArray<FName> Previous;
    TArray<FName> AppearanceOptions[3];
    int32 AppearanceChoice[3]={0,0,0};
    bool bAppearanceScanned=false;
};