#include "ERCharacter.h"
#include "GameFramework/PhysicsVolume.h"
#include "Camera/CameraTypes.h"
#include "EREquipmentView.h"
#include "TimerManager.h"


#include "ERSurvivalComponent.h"
#include "ERInventoryComponent.h"
#include "ERInventoryWidget.h"
#include "ERResourceNode.h"
#include "ERHUD.h"
#include "ERCreature.h"
#include "ERGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

// ====================================
// CONSTRUCTOR
// ====================================

AERCharacter::AERCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    EquipmentView=CreateDefaultSubobject<UEREquipmentView>(TEXT("EquipmentView"));

    GetCapsuleComponent()->InitCapsuleSize(
        42.0f, 96.0f
    );

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = true;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    Movement->bOrientRotationToMovement = false;
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->MaxWalkSpeedCrouched = CrouchSpeed;
    Movement->JumpZVelocity = 600.0f;
    Movement->AirControl = 0.35f;
    Movement->GravityScale = 1.0f;

    Movement->GetNavAgentPropertiesRef()
        .bCanCrouch = true;
    Movement->GetNavAgentPropertiesRef().bCanSwim=true;
    Movement->MaxSwimSpeed=220.f;
    Movement->BrakingDecelerationSwimming=650.f;

    FirstPersonCamera =
        CreateDefaultSubobject<UCameraComponent>(
            TEXT("FirstPersonCamera")
        );

    FirstPersonCamera->SetupAttachment(
        GetCapsuleComponent()
    );

    FirstPersonCamera->SetRelativeLocation(
        FVector(0.0f, 0.0f, 64.0f)
    );

    FirstPersonCamera->bUsePawnControlRotation =
        true;

    FirstPersonCamera->SetFieldOfView(90.0f);

    CameraBoom =
        CreateDefaultSubobject<USpringArmComponent>(
            TEXT("CameraBoom")
        );

    CameraBoom->SetupAttachment(
        GetCapsuleComponent()
    );

    CameraBoom->SetRelativeLocation(
        FVector(0.0f, 0.0f, 60.0f)
    );

    CameraBoom->TargetArmLength = 350.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;

    ThirdPersonCamera =
        CreateDefaultSubobject<UCameraComponent>(
            TEXT("ThirdPersonCamera")
        );

    ThirdPersonCamera->SetupAttachment(
        CameraBoom,
        USpringArmComponent::SocketName
    );

    ThirdPersonCamera->bUsePawnControlRotation =
        false;

    ThirdPersonCamera->SetFieldOfView(90.0f);

    SurvivalComponent =
        CreateDefaultSubobject<UERSurvivalComponent>(
            TEXT("SurvivalComponent")
        );

    InventoryComponent =
        CreateDefaultSubobject<UERInventoryComponent>(
            TEXT("InventoryComponent")
        );
}

// ====================================
// BEGIN AND END PLAY
// ====================================

void AERCharacter::BeginPlay()
{
    Super::BeginPlay();
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("ERH1Field")))
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,this,&AERCharacter::CheckFieldEquipment,3.f,false);
    }
#endif

    GetCharacterMovement()->MaxWalkSpeed =
        WalkSpeed;

    GetCharacterMovement()->MaxWalkSpeedCrouched =
        CrouchSpeed;

    UpdateCamera();
    AddTestItems();
}

void AERCharacter::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    ClearInteraction();

    if (IsInventoryOpen())
    {
        CloseInventory();
    }

    if (InventoryWidget)
    {
        InventoryWidget->RemoveFromParent();
        InventoryWidget = nullptr;
    }

    if (InventoryComponent) InventoryComponent->PackStations();
    Super::EndPlay(EndPlayReason);
}

// ====================================
// TICK
// ====================================

void AERCharacter::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    const auto* Water=GetPhysicsVolume();
    const bool CameraWet=Water && Water->bWaterVolume && Water->EncompassesPoint(OutResult.Location);
    SubmersionBlend=FMath::FInterpConstantTo(SubmersionBlend,CameraWet?1.f:0.f,DeltaTime,5.f);
    if (SubmersionBlend<=0.f) return;
    auto& PP=OutResult.PostProcessSettings;
    const auto Tint=PP.bOverride_SceneColorTint ? PP.SceneColorTint : FLinearColor::White;
    PP.bOverride_SceneColorTint=true;
    PP.SceneColorTint=Tint*FMath::Lerp(FLinearColor::White,FLinearColor(.29f,.73f,.84f),SubmersionBlend);
    PP.bOverride_VignetteIntensity=true;
    PP.VignetteIntensity=FMath::Lerp(PP.VignetteIntensity,.56f,SubmersionBlend);
    OutResult.PostProcessBlendWeight=FMath::Max(OutResult.PostProcessBlendWeight,SubmersionBlend);
}

void AERCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    auto* Move=GetCharacterMovement();
    if (Move->IsSwimming())
    {
        if (bIsSprinting) StopSprint();
        const auto* PC=Cast<APlayerController>(GetController());
        const bool Diving=PC && !IsInventoryOpen() && PC->IsInputKeyDown(EKeys::LeftControl);
        // Keep the head above water when treading, neutral buoyancy at depth.
        Move->Buoyancy=SurvivalComponent && !SurvivalComponent->bUnderwater && !Diving ? 1.65f : 1.f;
    }
    else Move->Buoyancy=1.f;
    UpdateFieldEquipment(DeltaTime);
    if (EquipmentView && IsLocallyControlled()) EquipmentView->Sync(InventoryComponent,bFirstPerson);

    UpdateSurvival();

    if (IsLocallyControlled())
    {
        if (!IsInventoryOpen())
        {
            UpdateMovementInput();
            UpdateInteraction();
        }
        else
        {
            ClearInteraction();
        }
    }
}

// ====================================
// INPUT
// ====================================

void AERCharacter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(
        PlayerInputComponent
    );

    if (!PlayerInputComponent)
    {
        return;
    }

    PlayerInputComponent->BindKey(
        EKeys::SpaceBar, IE_Pressed,
        this, &AERCharacter::StartJump
    );

    PlayerInputComponent->BindKey(
        EKeys::SpaceBar, IE_Released,
        this, &AERCharacter::EndJump
    );

    PlayerInputComponent->BindKey(
        EKeys::LeftShift, IE_Pressed,
        this, &AERCharacter::StartSprint
    );

    PlayerInputComponent->BindKey(
        EKeys::LeftShift, IE_Released,
        this, &AERCharacter::StopSprint
    );

    PlayerInputComponent->BindKey(
        EKeys::LeftControl, IE_Pressed,
        this, &AERCharacter::StartCrouch
    );

    PlayerInputComponent->BindKey(
        EKeys::LeftControl, IE_Released,
        this, &AERCharacter::StopCrouch
    );

    PlayerInputComponent->BindKey(
        EKeys::V, IE_Pressed,
        this, &AERCharacter::ToggleCamera
    );

    PlayerInputComponent->BindKey(
        EKeys::I, IE_Pressed,
        this, &AERCharacter::ToggleInventory
    );

    PlayerInputComponent->BindKey(
        EKeys::E, IE_Pressed,
        this, &AERCharacter::Interact
    );

#if !UE_BUILD_SHIPPING
    if (auto* Mode = GetWorld()->GetAuthGameMode<AERGameMode>())
        PlayerInputComponent->BindKey(EKeys::K, IE_Pressed, Mode, &AERGameMode::StartWildlifePreview);
#endif
    PlayerInputComponent->BindKey(EKeys::F6, IE_Pressed, this, &AERCharacter::QuickSave);
    PlayerInputComponent->BindKey(EKeys::F9, IE_Pressed, this, &AERCharacter::QuickLoad);
    PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &AERCharacter::OfferBerries);
    PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &AERCharacter::OfferWater);
    PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &AERCharacter::ShowProgress);
    PlayerInputComponent->BindKey(EKeys::L, IE_Pressed, this, &AERCharacter::DeployStation);
    PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &AERCharacter::RepairTool);
    PlayerInputComponent->BindKey(EKeys::T, IE_Pressed, this, &AERCharacter::PickupStack);
    PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &AERCharacter::TogglePack);
    PlayerInputComponent->BindKey(EKeys::J, IE_Pressed, this, &AERCharacter::ToggleBoots);

    PlayerInputComponent->BindKey(
        EKeys::One, IE_Pressed,
        this, &AERCharacter::UseHotbar1
    );

    PlayerInputComponent->BindKey(
        EKeys::Two, IE_Pressed,
        this, &AERCharacter::UseHotbar2
    );

    PlayerInputComponent->BindKey(
        EKeys::Three, IE_Pressed,
        this, &AERCharacter::UseHotbar3
    );

    PlayerInputComponent->BindKey(
        EKeys::Four, IE_Pressed,
        this, &AERCharacter::UseHotbar4
    );

    PlayerInputComponent->BindKey(
        EKeys::Five, IE_Pressed,
        this, &AERCharacter::UseHotbar5
    );

    PlayerInputComponent->BindKey(
        EKeys::Six, IE_Pressed,
        this, &AERCharacter::UseHotbar6
    );

    PlayerInputComponent->BindKey(
        EKeys::Seven, IE_Pressed,
        this, &AERCharacter::UseHotbar7
    );

    PlayerInputComponent->BindKey(
        EKeys::Eight, IE_Pressed,
        this, &AERCharacter::UseHotbar8
    );

    PlayerInputComponent->BindKey(
        EKeys::Nine, IE_Pressed,
        this, &AERCharacter::UseHotbar9
    );

    PlayerInputComponent->BindKey(
        EKeys::Zero, IE_Pressed,
        this, &AERCharacter::UseHotbar0
    );
}

// ====================================
// MOVEMENT
// ====================================

void AERCharacter::UpdateMovementInput()
{
    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        return;
    }

    APlayerController* PC =
        Cast<APlayerController>(GetController());

    if (!PC)
    {
        return;
    }

    float ForwardValue = 0.0f;
    float RightValue = 0.0f;

    if (PC->IsInputKeyDown(EKeys::W))
        ForwardValue += 1.0f;

    if (PC->IsInputKeyDown(EKeys::S))
        ForwardValue -= 1.0f;

    if (PC->IsInputKeyDown(EKeys::D))
        RightValue += 1.0f;

    if (PC->IsInputKeyDown(EKeys::A))
        RightValue -= 1.0f;

    const FRotator YawRotation(
        0.0f,
        PC->GetControlRotation().Yaw,
        0.0f
    );

    const FVector ForwardDirection =
        FRotationMatrix(YawRotation)
        .GetUnitAxis(EAxis::X);

    const FVector RightDirection =
        FRotationMatrix(YawRotation)
        .GetUnitAxis(EAxis::Y);

    const bool Swimming=GetCharacterMovement()->IsSwimming();
    const float Vertical=Swimming ? float(PC->IsInputKeyDown(EKeys::SpaceBar))-float(PC->IsInputKeyDown(EKeys::LeftControl)) : 0.f;
    const FVector MovementDirection =
        (Swimming ? PC->GetControlRotation().Vector() : ForwardDirection) * ForwardValue +
        RightDirection * RightValue + FVector::UpVector*Vertical;

    if (!MovementDirection.IsNearlyZero())
    {
        AddMovementInput(
            MovementDirection.GetSafeNormal(),
            1.0f
        );
    }

    float MouseX = 0.0f;
    float MouseY = 0.0f;

    PC->GetInputMouseDelta(MouseX, MouseY);

    AddControllerYawInput(
        MouseX * MouseSensitivity
    );

    AddControllerPitchInput(
        -MouseY * MouseSensitivity
    );
}

// ====================================
// SURVIVAL
// ====================================

void AERCharacter::UpdateSurvival()
{
    if (!SurvivalComponent)
    {
        return;
    }

    if (!SurvivalComponent->IsAlive())
    {
        StopSprint();

        GetCharacterMovement()->DisableMovement();

        ClearInteraction();

        if (IsInventoryOpen())
        {
            CloseInventory();
        }

        return;
    }

    if (bIsSprinting &&
        !SurvivalComponent->CanSprint())
    {
        StopSprint();
    }
}

// ====================================
// SPRINT
// ====================================

void AERCharacter::StartSprint()
{
    if (IsInventoryOpen() || bIsCrouched || GetCharacterMovement()->IsSwimming())
    {
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->CanSprint())
    {
        return;
    }

    bIsSprinting = true;

    GetCharacterMovement()->MaxWalkSpeed =
        SprintSpeed;

    if (SurvivalComponent)
    {
        SurvivalComponent->SetSprinting(true);
    }
}

void AERCharacter::StopSprint()
{
    bIsSprinting = false;

    GetCharacterMovement()->MaxWalkSpeed =
        WalkSpeed;

    if (SurvivalComponent)
    {
        SurvivalComponent->SetSprinting(false);
    }
}

// ====================================
// CROUCH
// ====================================

void AERCharacter::StartCrouch()
{
    if (GetCharacterMovement()->IsSwimming()) return;
    if (IsInventoryOpen())
    {
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        return;
    }

    StopSprint();
    Crouch();
}

void AERCharacter::StopCrouch()
{
    UnCrouch();
}

// ====================================
// JUMP
// ====================================

void AERCharacter::StartJump()
{
    if (GetCharacterMovement()->IsSwimming()) return;
    if (IsInventoryOpen())
    {
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        return;
    }

    Jump();
}

void AERCharacter::EndJump()
{
    StopJumping();
}

// ====================================
// CAMERA
// ====================================

void AERCharacter::ToggleCamera()
{
    if (IsInventoryOpen())
    {
        return;
    }

    bFirstPerson = !bFirstPerson;
    UpdateCamera();
}

void AERCharacter::UpdateCamera()
{
    if (FirstPersonCamera)
    {
        FirstPersonCamera->SetActive(
            bFirstPerson
        );
    }

    if (ThirdPersonCamera)
    {
        ThirdPersonCamera->SetActive(
            !bFirstPerson
        );
    }
}

// ====================================
// INVENTORY
// ====================================

bool AERCharacter::IsInventoryOpen() const
{
    return InventoryComponent &&
        InventoryComponent->IsInventoryOpen();
}

void AERCharacter::ToggleInventory()
{
    if (IsInventoryOpen())
    {
        CloseInventory();
    }
    else
    {
        OpenInventory();
    }
}

void AERCharacter::OpenInventory()
{
    if (!IsLocallyControlled() ||
        !InventoryComponent ||
        IsInventoryOpen())
    {
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        return;
    }

    APlayerController* PC =
        Cast<APlayerController>(GetController());

    if (!PC)
    {
        return;
    }

    if (!InventoryWidget)
    {
        InventoryWidget =
            CreateWidget<UERInventoryWidget>(
                PC,
                UERInventoryWidget::StaticClass()
            );
    }

    if (!InventoryWidget)
    {
        return;
    }

    InventoryWidget->SetInventoryComponent(
        InventoryComponent
    );

    InventoryWidget->SetIsFocusable(false);
    InventoryWidget->AddToViewport(100);
    InventoryWidget->RefreshInventory();

    InventoryComponent->ToggleInventory();

    StopSprint();
    StopJumping();
    ClearInteraction();

    PC->SetIgnoreMoveInput(true);
    PC->SetIgnoreLookInput(true);

    PC->bShowMouseCursor = true;

    FInputModeGameAndUI InputMode;

    InputMode.SetHideCursorDuringCapture(false);

    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    PC->SetInputMode(InputMode);
}

void AERCharacter::CloseInventory()
{
    if (InventoryComponent) InventoryComponent->OpenChest=InventoryComponent->StorageIndex=INDEX_NONE;
    if (EquipmentView) EquipmentView->HideInspection();
    if (!IsInventoryOpen())
    {
        return;
    }

    if (InventoryWidget)
    {
        InventoryWidget->RemoveFromParent();
    }

    if (InventoryComponent)
    {
        InventoryComponent->ToggleInventory();
    }

    APlayerController* PC =
        Cast<APlayerController>(GetController());

    if (PC)
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);

        PC->bShowMouseCursor = false;

        FInputModeGameOnly InputMode;

        PC->SetInputMode(InputMode);
    }
}

// ====================================
// RESOURCE DETECTION
// ====================================

AERResourceNode* AERCharacter::FindResource() const
{
    if (!GetWorld())
    {
        return nullptr;
    }

    const UCameraComponent* ActiveCamera =
        bFirstPerson
        ? FirstPersonCamera.Get()
        : ThirdPersonCamera.Get();

    if (!ActiveCamera)
    {
        return nullptr;
    }

    const FVector Start =
        ActiveCamera->GetComponentLocation();

    const FVector Forward =
        ActiveCamera->GetForwardVector();

    const float TraceDistance =
        InteractionDistance +
        (bFirstPerson ? 0.0f : 400.0f);

    const FVector End =
        Start + Forward * TraceDistance;

    FHitResult HitResult;
    FCollisionQueryParams QueryParams;

    QueryParams.AddIgnoredActor(this);

    const bool bHit =
        GetWorld()->LineTraceSingleByChannel(
            HitResult,
            Start,
            End,
            ECC_Visibility,
            QueryParams
        );

    if (!bHit)
    {
        return nullptr;
    }

    AERResourceNode* Resource =
        Cast<AERResourceNode>(
            HitResult.GetActor()
        );

    if (!IsValid(Resource) ||
        !Resource->IsAvailable())
    {
        return nullptr;
    }

    const float Distance =
        FVector::Dist(
            GetActorLocation(),
            HitResult.ImpactPoint
        );

    if (Distance > InteractionDistance)
    {
        return nullptr;
    }

    return Resource;
}

AERResourceNode* AERCharacter::GetFocusedResource() const
{
    if (IsValid(FocusedResource.Get()) &&
        FocusedResource->IsAvailable())
    {
        return FocusedResource.Get();
    }

    return nullptr;
}

void AERCharacter::UpdateInteraction()
{
    if (IsInventoryOpen() ||
        !IsLocallyControlled())
    {
        ClearInteraction();
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        ClearInteraction();
        return;
    }

    if (InventoryComponent && !InventoryComponent->Chests.IsEmpty())
    {
        const int32 Target=InventoryComponent->AimChest();
        if (Target!=INDEX_NONE)
        {
            FocusedResource=nullptr;
            if (GEngine) GEngine->AddOnScreenDebugMessage(91029,.12f,FColor::White,
                FString::Printf(TEXT("Chest %d  |  %d/24  |  E: Open   L: Pack empty chest"),Target+1,InventoryComponent->Chests[Target].Items.Num()));
            return;
        }
    }
    FocusedResource = FindResource();
}

void AERCharacter::ClearInteraction()
{
    FocusedResource = nullptr;
}

// ====================================
// INTERACT
// ====================================

void AERCharacter::TogglePack() { ToggleGear(InventoryComponent && InventoryComponent->bLargePack ? TEXT("ExpeditionPack"):TEXT("WovenPack")); }
void AERCharacter::ToggleBoots() { ToggleGear(TEXT("TrailBoots")); }

void AERCharacter::ToggleGear(FName Gear)
{
    if (!IsLocallyControlled() || IsInventoryOpen() || !InventoryComponent ||
        (SurvivalComponent && !SurvivalComponent->IsAlive())) return;
    const bool Pack = Gear == TEXT("WovenPack") || Gear==TEXT("ExpeditionPack");
    const bool WasEquipped = Pack ? InventoryComponent->HasBackpack() : InventoryComponent->HasBoots();
    const bool Changed = InventoryComponent->ToggleGear(Gear);
    const FString Name = Gear==TEXT("ExpeditionPack")? TEXT("EXPEDITION PACK") : Pack ? TEXT("WOVEN PACK") : TEXT("TRAIL BOOTS");
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* HUD = Cast<AERHUD>(PC->GetHUD()))
            HUD->AddInteractionWarning(Changed
                ? Name + (WasEquipped ? TEXT(" REMOVED") : TEXT(" EQUIPPED"))
                : (WasEquipped ? FString(TEXT("NOT ENOUGH SPACE")) : Name + TEXT(" REQUIRED")));
}

void AERCharacter::RepairTool()
{
    if (!IsLocallyControlled() || IsInventoryOpen() || !InventoryComponent ||
        (SurvivalComponent && !SurvivalComponent->IsAlive())) return;
    const FString Message = InventoryComponent->RepairSelectedTool();
    if (auto* PC = Cast<APlayerController>(GetController()))
        if (auto* HUD = Cast<AERHUD>(PC->GetHUD()))
            HUD->AddInteractionWarning(Message);
}

void AERCharacter::Interact()
{
    if (!IsLocallyControlled() ||
        IsInventoryOpen() ||
        !InventoryComponent)
    {
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        return;
    }

    const int32 Target=InventoryComponent->AimChest();
    if (Target!=INDEX_NONE)
    {
        InventoryComponent->OpenChest=Target;
        InventoryComponent->StorageIndex=INDEX_NONE;
        OpenInventory();
        if (!IsInventoryOpen()) InventoryComponent->OpenChest=INDEX_NONE;
        return;
    }
    AERResourceNode* Resource =
        FindResource();

    if (!IsValid(Resource))
    {
        return;
    }

    const FName ItemID =
        Resource->GetResourceID();

    const FString ItemName =
        Resource->GetResourceName();

    const int32 OldCount =
        InventoryComponent->GetItemCount(ItemID);

    const bool bSuccess =
        Resource->GatherResource(
            InventoryComponent
        );

    const int32 NewCount =
        InventoryComponent->GetItemCount(ItemID);

    const int32 AddedAmount =
        NewCount - OldCount;
    if (EquipmentView && bSuccess && AddedAmount>0) EquipmentView->PlayGather(bFirstPerson);
    if (HasAuthority() && bSuccess && AddedAmount > 0) Progression.Award(AddedAmount);

    APlayerController* PC =
        Cast<APlayerController>(GetController());

    if (PC)
    {
        AERHUD* ERHUD =
            Cast<AERHUD>(PC->GetHUD());

        if (ERHUD)
        {
            if (bSuccess && AddedAmount > 0)
            {
                ERHUD->AddGatherNotification(
                    ItemID,
                    ItemName,
                    AddedAmount
                );
            }
            else
            {
                ERHUD->AddInteractionWarning(
                    TEXT("NOT ENOUGH INVENTORY SPACE")
                );
            }
        }
    }

    UpdateInteraction();
}

// ====================================
// HOTBAR
// ====================================

void AERCharacter::UseHotbarSlot(int32 Index)
{
    if (!InventoryComponent ||
        IsInventoryOpen() ||
        !IsLocallyControlled())
    {
        return;
    }

    if (SurvivalComponent &&
        !SurvivalComponent->IsAlive())
    {
        return;
    }

    InventoryComponent->UseHotbarSlot(Index);
}

void AERCharacter::UseHotbar1()
{
    UseHotbarSlot(0);
}

void AERCharacter::UseHotbar2()
{
    UseHotbarSlot(1);
}

void AERCharacter::UseHotbar3()
{
    UseHotbarSlot(2);
}

void AERCharacter::UseHotbar4()
{
    UseHotbarSlot(3);
}

void AERCharacter::UseHotbar5()
{
    UseHotbarSlot(4);
}

void AERCharacter::UseHotbar6()
{
    UseHotbarSlot(5);
}

void AERCharacter::UseHotbar7()
{
    UseHotbarSlot(6);
}

void AERCharacter::UseHotbar8()
{
    UseHotbarSlot(7);
}

void AERCharacter::UseHotbar9()
{
    UseHotbarSlot(8);
}

void AERCharacter::UseHotbar0()
{
    UseHotbarSlot(9);
}

// ====================================
// TEST ITEMS
// ====================================

void AERCharacter::AddTestItems()
{
    if (!InventoryComponent)
    {
        return;
    }

    InventoryComponent->AddItem(
        FName(TEXT("Wood")),
        TEXT("Wood"), 50, 100
    );

    InventoryComponent->AddItem(
        FName(TEXT("Stone")),
        TEXT("Stone"), 35, 100
    );

    InventoryComponent->AddItem(
        FName(TEXT("Fiber")),
        TEXT("Fiber"), 25, 100
    );

    InventoryComponent->AddItem(
        FName(TEXT("Berries")),
        TEXT("Berries"), 15, 50
    );

    InventoryComponent->AddItem(
        FName(TEXT("Water")),
        TEXT("Water"), 5, 10
    );

    InventoryComponent->AddItem(
        FName(TEXT("Metal")),
        TEXT("Metal"), 10, 100
    );
}

void AERCharacter::OfferWater() { OfferCare(TEXT("Water")); }
void AERCharacter::OfferBerries() { OfferCare(TEXT("Berries")); }

void AERCharacter::ShowProgress()
{
    auto* PC = Cast<APlayerController>(GetController());
    if (PC && !IsInventoryOpen())
        if (auto* HUD = Cast<AERHUD>(PC->GetHUD()))
            HUD->AddInteractionWarning(FString::Printf(TEXT("Level %d  |  %d XP"), Progression.Level(), Progression.Experience));
}

void AERCharacter::OfferCare(FName Item)
{
    if (!IsLocallyControlled() || !HasAuthority() || IsInventoryOpen() || !InventoryComponent ||
        !SurvivalComponent || !SurvivalComponent->IsAlive()) return;
    auto* Camera = bFirstPerson ? FirstPersonCamera.Get() : ThirdPersonCamera.Get();
    auto* PC = Cast<APlayerController>(GetController());
    if (!Camera || !PC) return;
    const FVector Start = Camera->GetComponentLocation();
    const FVector End = Start + Camera->GetForwardVector() * (InteractionDistance + (bFirstPerson ? 0.f : 400.f));
    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_Pawn), Params);
    auto* Animal = Cast<AERCreature>(Hit.GetActor());
    auto* HUD = Cast<AERHUD>(PC->GetHUD());
    if (IsValid(Animal)) Params.AddIgnoredActor(Animal);
    if (!IsValid(Animal) || !Animal->IsAlive() || GetDistanceTo(Animal) > InteractionDistance ||
        GetWorld()->LineTraceTestByChannel(GetPawnViewLocation(), Animal->GetActorLocation(), ECC_Visibility,
            Params))
    {
        if (HUD) HUD->AddInteractionWarning(TEXT("Aim at a nearby animal"));
        return;
    }
    const bool bAccepted = Animal->Needs.Offer(*InventoryComponent, Animal->CreatureID, Item);
    if (bAccepted) Progression.Award(5);
    if (HUD) HUD->AddInteractionWarning(FString::Printf(TEXT("%s | %s | Trust %d/100"),
        *Animal->CreatureName, bAccepted ? TEXT("Accepted +5 XP") : TEXT("Not accepted"), Animal->Needs.Trust));
}
