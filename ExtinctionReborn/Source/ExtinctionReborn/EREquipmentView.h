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
    void PlayGather(bool First);
    UTextureRenderTarget2D* Inspect(FName Id,bool Character,float Step);
    void HideInspection();

private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Held;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Arms;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Outfit;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Display;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> ItemTarget;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> PersonTarget;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Fill;
    UPROPERTY() TMap<FName,TObjectPtr<class UAnimSequence>> Motions;
    FName BodyMotion, ArmMotion, PreviousGait;
    bool BodyBusy=false, ArmBusy=false;
    FName Current;
    FName DisplayId;
    bool bFirst=false;
    bool bReady=false;
    float ItemAngle=0;
    float PersonAngle=0;
    TArray<FName> Previous;
};