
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
    void OfferWater();
    void OfferBerries();
    void OfferCare(FName Item);
    void ShowProgress();
    void QuickSave();
    void QuickLoad();
    bool TransferPlayer(bool bSaving);

    virtual void Tick(float DeltaTime) override;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
    float SubmersionBlend=0.f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Survival")
    TObjectPtr<UERSurvivalComponent> SurvivalComponent;

    UPROPERTY(VisibleAnywhere, Category = "ER|Inventory")
    TObjectPtr<UERInventoryComponent> InventoryComponent;

    AERResourceNode* GetFocusedResource() const;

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

    UPROPERTY(EditAnywhere, Category = "ER|Interaction")
    float InteractionDistance = 350.0f;

private:
    UPROPERTY(Transient) TObjectPtr<class USpotLightComponent> FieldLamp;
    bool bOpticsActive=false;
    float PickupHintDelay=0, LightTime=0, ZoomTime=0;
    void UpdateFieldEquipment(float Delta);
    void PickupStack();
    void CheckFieldEquipment();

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

    bool IsInventoryOpen() const;

    void AddTestItems();

    void UpdateInteraction();
    void Interact();
    void RepairTool();
    void DeployStation();
    void TogglePack();
    void ToggleBoots();
    void ToggleGear(FName Gear);
    void ClearInteraction();

    AERResourceNode* FindResource() const;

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
