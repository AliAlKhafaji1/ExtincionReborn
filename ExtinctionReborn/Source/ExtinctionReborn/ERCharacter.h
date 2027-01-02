
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ERProgression.h"
#include "ERCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UERSurvivalComponent;
class UERInventoryComponent;
class UERInventoryWidget;
class AERResourceNode;

UCLASS()
class EXTINCTIONREBORN_API AERCharacter : public ACharacter
{
    GENERATED_BODY()

public:

    friend class UEREquipmentView;
    AERCharacter();
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UEREquipmentView> EquipmentView;
    FERProgression Progression;
    UPROPERTY() FIntVector Training63 = FIntVector::ZeroValue;
    UPROPERTY() FString Tribe63;
    UPROPERTY() FVector Camp63 = FVector::ZeroVector;
    UPROPERTY() bool bCamp63 = false;

    void OfferWater();
    void OfferBerries();
    void OfferCare(FName Item);
    void ShowProgress();
    void QuickSave();
    void QuickLoad();
    bool TransferPlayer(bool bSaving);

    virtual void Tick(float DeltaTime) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInterface> WaterOptics;
    float SubmersionBlend=0.f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Survival")
    TObjectPtr<UERSurvivalComponent> SurvivalComponent;

    UPROPERTY(VisibleAnywhere, Category = "ER|Inventory")
    TObjectPtr<UERInventoryComponent> InventoryComponent;

    AERResourceNode* GetFocusedResource() const;
    bool IsInventoryOpen() const;

protected:

    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    virtual void SetupPlayerInputComponent(
        UInputComponent* PlayerInputComponent
    ) override;

    UPROPERTY(VisibleAnywhere, Category = "ER|Camera")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY(VisibleAnywhere, Category = "ER|Camera")
    TObjectPtr<UCameraComponent> ThirdPersonCamera;

    UPROPERTY(VisibleAnywhere, Category = "ER|Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float WalkSpeed = 450.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float SprintSpeed = 850.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Movement")
    float CrouchSpeed = 220.0f;

    UPROPERTY(EditAnywhere, Category = "ER|Camera")
    float MouseSensitivity = 1.0f;
    friend class USWSession;

    UPROPERTY(EditAnywhere, Category = "ER|Interaction")
    float InteractionDistance = 350.0f;

private:
    UPROPERTY(Transient) TObjectPtr<class USpotLightComponent> FieldLamp;
    bool bOpticsActive=false;
    float PickupHintDelay=0, LightTime=0, ZoomTime=0;
    void UpdateFieldEquipment(float Delta);
    void PickupStack();
    void CheckFieldEquipment();
    UPROPERTY(Transient)
    TObjectPtr<class AStaticMeshActor> FoundationPreview;
    void ToggleFoundation();
    void CancelFoundation();
    void ConfirmFoundation();
    void UpdateFoundation();
    FVector FoundationAim() const;
    bool FoundationSite(FVector Aim,FVector& Result) const;
    bool PlaceFoundation(FVector Aim);
    void TestFoundation();
    void BuildCabin();
    void GrowFood();
    void RecordCamp(class UERPlayerSave* Data);
    void RestoreCamp(class UERPlayerSave* Data);

    UPROPERTY()
    TObjectPtr<UERInventoryWidget> InventoryWidget;

    UPROPERTY()
    TObjectPtr<AERResourceNode> FocusedResource;

    bool bFirstPerson = true;
    bool bIsSprinting = false;

    void UpdateMovementInput();
    void UpdateSurvival();

    void StartSprint();
    void StopSprint();

    void StartCrouch();
    void StopCrouch();

    void StartJump();
    void EndJump();

    void ToggleCamera();
    void UpdateCamera();

    void ToggleInventory();
    void OpenInventory();
    void CloseInventory();


    void AddTestItems();

    void UpdateInteraction();
    void Interact();
    void PrimaryStrike();
    void AlternateStrike();
    void StrikeTool(bool Side);
    void GatherNode(AERResourceNode* Resource, bool Animate, const FHitResult* Contact=nullptr);
    void HarvestBurst(FName Id,const FHitResult& Contact);
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> HarvestMeshes;
    float StancePhase=0.f;
    void UpdateStanceView(float Delta);
    virtual void OnStartCrouch(float Adjust,float Scaled) override;
    virtual void OnEndCrouch(float Adjust,float Scaled) override;
    double NextStrikeTime=0;
    void RepairTool();
    void DeployStation();
    void TogglePack();
    void ToggleBoots();
    void ToggleGear(FName Gear);
    void ClearInteraction();

    AERResourceNode* FindResource(FHitResult* Contact=nullptr) const;

    void UseHotbarSlot(int32 Index);

    void UseHotbar1();
    void UseHotbar2();
    void UseHotbar3();
    void UseHotbar4();
    void UseHotbar5();
    void UseHotbar6();
    void UseHotbar7();
    void UseHotbar8();
    void UseHotbar9();
    void UseHotbar0();
};
