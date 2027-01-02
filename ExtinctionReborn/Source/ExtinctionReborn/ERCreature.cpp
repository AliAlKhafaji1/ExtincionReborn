
#include "ERCreature.h"
#include "ERAquatic.h"
#include "ERWolfAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "ERCreatureDatabase.h"
#include "ERCreatureAIController.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

AERCreature::AERCreature()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(
        42.0f,
        96.0f
    );

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    if (Movement)
    {
        Movement->bOrientRotationToMovement = true;

        Movement->bUseControllerDesiredRotation = false;

        Movement->RotationRate =
            FRotator(0.0f, 120.0f, 0.0f);

        Movement->MaxWalkSpeed = 180.0f;

        Movement->MaxAcceleration = 350.0f;

        Movement->BrakingDecelerationWalking = 400.0f;

        Movement->GroundFriction = 6.0f;

        Movement->MaxStepHeight = 45.0f;

        Movement->SetWalkableFloorAngle(45.0f);
    }

    AIControllerClass = AERCreatureAIController::StaticClass();
    AutoPossessAI =
        EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AERCreature::BeginPlay()
{
    Super::BeginPlay();

    InitializeCreature();
    FlightOrigin = GetActorLocation();
    if (bPreviewAgent || CreatureID == TEXT("Wolf"))
    {
        auto* Movement = GetCharacterMovement();
        Movement->GetNavMovementProperties()->bUseAccelerationForPaths = true;
        Movement->bUseSeparateBrakingFriction = true;
        Movement->BrakingFriction = 0.f;
        Movement->AvoidanceConsiderationRadius = 450.f;
        Movement->SetAvoidanceEnabled(true);
        auto* MeshAsset = GetMesh()->GetSkeletalMeshAsset();
        if (MeshAsset && IdleAnimation && WalkAnimation && RunAnimation && WalkClipSpeed > 0.f &&
            IdleAnimation->GetSkeleton() == MeshAsset->GetSkeleton() &&
            WalkAnimation->GetSkeleton() == MeshAsset->GetSkeleton() &&
            RunAnimation->GetSkeleton() == MeshAsset->GetSkeleton())
        {
            GetMesh()->SetAnimInstanceClass(UERWolfAnimInstance::StaticClass());
            if (FParse::Param(FCommandLine::Get(), TEXT("ERTestPaws")))
                GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        }
    }
    if (auto* AI = Cast<AERCreatureAIController>(GetController()))
    {
        AI->StartCreatureAI();
    }
}

void AERCreature::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!IsAlive())
    {
        return;
    }

    if (HasAuthority() && CreatureType != EERCreatureType::Zombie)
        Needs.Advance(DeltaTime);
    if (SwimRadius > 0.f)
    {
        if (HasAuthority()) TickSwimming(DeltaTime);
        return;
    }
    if (FlightClip)
    {
        if (HasAuthority()) TickFlight(DeltaTime);
        return;
    }
    UpdateCreatureMovement();

    UpdateCreatureStamina(DeltaTime);

    UpdateCreatureState();
    UpdateLocomotion();
#if !UE_BUILD_SHIPPING
    static const bool bCheckRig = FParse::Param(FCommandLine::Get(), TEXT("ERCheckRig"));
    if (bPreviewAgent && bCheckRig && GFrameCounter % 150 == 0)
    {
        const auto Head = GetMesh()->GetSocketTransform(TEXT("head"), RTS_Actor).GetLocation();
        const auto Foot = GetMesh()->GetSocketTransform(TEXT("LRearFoot"), RTS_Actor).GetLocation();
        UE_LOG(LogTemp, Log, TEXT("ER pose %s speed=%.1f head=%s foot=%s"), *CreatureName,
            CurrentMovementSpeed, *Head.ToString(), *Foot.ToString());
    }
#endif
}

void AERCreature::InitializeCreature()
{
    if (bUseCreatureDatabase)
    {
        LoadCreatureProfile();
    }

    MaxHealth = FMath::Max(1.0f, MaxHealth);

    MaxStamina = FMath::Max(1.0f, MaxStamina);

    Health = MaxHealth;

    Stamina = MaxStamina;

    CreatureState = EERCreatureState::Idle;

    bIsRunning = false;

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    if (Movement)
    {
        Movement->MaxWalkSpeed = WalkSpeed;

        Movement->MaxAcceleration =
            MovementAcceleration;

        Movement->BrakingDecelerationWalking =
            MovementDeceleration;

        Movement->RotationRate =
            FRotator(0.0f, TurnSpeed, 0.0f);
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Creature initialized: %s | ID: %s"),
        *CreatureName,
        *CreatureID.ToString()
    );
}

bool AERCreature::LoadCreatureProfile()
{
    FERCreatureData Data;

    if (!UERCreatureDatabase::FindCreature(
        CreatureID,
        Data))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("ER Creature profile not found: %s"),
            *CreatureID.ToString()
        );

        return false;
    }

    if (!UERCreatureDatabase::ApplyCreatureData(
        this,
        CreatureID))
    {
        return false;
    }

    bSocialCreature = Data.bSocial;

    bNocturnalCreature = Data.bNocturnal;

    return true;
}

bool AERCreature::SetCreatureID(FName NewCreatureID)
{
    if (NewCreatureID.IsNone())
    {
        return false;
    }

    FERCreatureData Data;

    if (!UERCreatureDatabase::FindCreature(
        NewCreatureID,
        Data))
    {
        return false;
    }

    CreatureID = NewCreatureID;

    return LoadCreatureProfile();
}

void AERCreature::UpdateCreatureMovement()
{
    CurrentMovementSpeed = GetVelocity().Size2D();

    UCharacterMovementComponent* Movement =
        GetCharacterMovement();

    if (!Movement)
    {
        return;
    }

    if (CreatureState == EERCreatureState::Resting ||
        CreatureState == EERCreatureState::Sleeping)
    {
        Movement->MaxWalkSpeed = 0.0f;

        return;
    }

    float SpeedLimit = bIsRunning ? RunSpeed : WalkSpeed;
    if (bPreviewAgent || CreatureID == TEXT("Wolf"))
    {
        if (const auto* AI = Cast<AERCreatureAIController>(GetController()))
        {
            const auto* Path = AI->GetPathFollowingComponent();
            if (Path && Path->GetStatus() == EPathFollowingStatus::Moving)
            {
                const FVector ToCorner = Path->GetCurrentTargetLocation() - GetActorLocation();
                const float Facing = FVector::DotProduct(GetActorForwardVector(), ToCorner.GetSafeNormal2D());
                // Slow down through tight turns and approach at walking speed.
                const float Cruise = FMath::Min(SpeedLimit, bPreviewAgent ? RunClipSpeed * 1.65f : 550.f);
                const float TurnLimit = FMath::Lerp(WalkSpeed * .3f, Cruise,
                    FMath::Clamp(Facing, 0.f, 1.f));
                const float Remaining = FMath::Max(0.f, float(ToCorner.Size2D()) - 150.f);
                const float BrakeLimit = FMath::Sqrt(FMath::Square(WalkSpeed) +
                    2.f * FMath::Max(1.f, MovementDeceleration) * Remaining);
                SpeedLimit = FMath::Min(TurnLimit, BrakeLimit);
            }
        }
    }
    Movement->MaxWalkSpeed = SpeedLimit;
}

void AERCreature::UpdateCreatureStamina(
    float DeltaTime)
{
    if (bIsRunning && CurrentMovementSpeed > 10.0f)
    {
        Stamina -= StaminaDrainRate * DeltaTime;
    }
    else
    {
        Stamina += StaminaRecoveryRate * DeltaTime;
    }

    Stamina = FMath::Clamp(
        Stamina,
        0.0f,
        MaxStamina
    );

    if (Stamina <= 0.0f)
    {
        StopRunning();
    }
}

void AERCreature::UpdateCreatureState()
{
    if (CreatureState == EERCreatureState::Resting ||
        CreatureState == EERCreatureState::Sleeping)
    {
        return;
    }

    if (CurrentMovementSpeed < 5.0f)
    {
        CreatureState = EERCreatureState::Idle;
    }
    else if (bIsRunning &&
        CurrentMovementSpeed > WalkSpeed + 5.0f)
    {
        CreatureState = EERCreatureState::Running;
    }
    else
    {
        CreatureState = EERCreatureState::Walking;
    }
}

void AERCreature::StartRunning()
{
    if (!CanRun())
    {
        return;
    }

    bIsRunning = true;

    UpdateCreatureMovement();
}

void AERCreature::StopRunning()
{
    bIsRunning = false;

    UpdateCreatureMovement();
}

void AERCreature::StartResting()
{
    bIsRunning = false;

    CreatureState = EERCreatureState::Resting;

    GetCharacterMovement()->StopMovementImmediately();

    UpdateCreatureMovement();
}

void AERCreature::StartSleeping()
{
    bIsRunning = false;

    CreatureState = EERCreatureState::Sleeping;

    GetCharacterMovement()->StopMovementImmediately();

    UpdateCreatureMovement();
}

void AERCreature::WakeUp()
{
    CreatureState = EERCreatureState::Idle;

    bIsRunning = false;

    UpdateCreatureMovement();
}

void AERCreature::RestoreHealth(float Amount)
{
    if (Amount <= 0.0f || !IsAlive())
    {
        return;
    }

    Health = FMath::Clamp(
        Health + Amount,
        0.0f,
        MaxHealth
    );
}

bool AERCreature::IsAlive() const
{
    return Health > 0.0f;
}

bool AERCreature::CanRun() const
{
    return IsAlive() &&
        Stamina > 10.0f &&
        CreatureState != EERCreatureState::Sleeping &&
        CreatureState != EERCreatureState::Resting;
}

float AERCreature::GetHealthPercent() const
{
    return MaxHealth > 0.0f
        ? FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f)
        : 0.0f;
}

float AERCreature::GetStaminaPercent() const
{
    return MaxStamina > 0.0f
        ? FMath::Clamp(Stamina / MaxStamina, 0.0f, 1.0f)
        : 0.0f;
}

void AERCreature::UpdateLocomotion()
{
    auto* Body = GetMesh();
    if (!Body || !Body->GetSkeletalMeshAsset() || !IdleAnimation || !WalkAnimation || !RunAnimation)
        return;

    if (Cast<UERWolfAnimInstance>(Body->GetAnimInstance())) return;

    // Keep the current gait around the thresholds to prevent flickering.
    const bool bMoving = CurrentMovementSpeed > (ActiveClip == IdleAnimation ? 8.f : 3.f);
    const bool bFast = CurrentMovementSpeed > WalkSpeed * (ActiveClip == RunAnimation ? 1.15f : 1.4f);
    UAnimSequence* Clip = !bMoving ? IdleAnimation.Get() :
        (bFast ? RunAnimation.Get() : WalkAnimation.Get());
    if (Clip->GetSkeleton() != Body->GetSkeletalMeshAsset()->GetSkeleton())
        return;

    if (Clip != ActiveClip)
    {
        Body->PlayAnimation(Clip, true);
        ActiveClip = Clip;
        UE_LOG(LogTemp, Verbose, TEXT("ER Locomotion: %s walk=%.1f run=%.1f"),
            *Clip->GetName(), WalkClipSpeed, RunClipSpeed);
    }
    const float WalkReference = WalkClipSpeed > 0.f ? WalkClipSpeed : WalkSpeed;
    const float ReferenceSpeed = bFast ? RunClipSpeed : WalkReference;
    // Match stance travel to ground velocity, including braking and slow turns.
    const float Rate = bMoving ? CurrentMovementSpeed / FMath::Max(1.f, ReferenceSpeed) : 1.f;
    if (!bMoving && IdleAnimation == WalkAnimation)
    {
        Body->SetPlayRate(0.f);
        return;
    }
    Body->SetPlayRate(WalkClipSpeed > 0.f ? FMath::Clamp(Rate, .1f, 2.1f)
                                          : FMath::Clamp(Rate, .65f, 1.45f));
}

void AERCreature::TickFlight(float Seconds)
{
    auto* Move = GetCharacterMovement();
    const bool Bat = CreatureID == TEXT("Bat");
    const FVector Here = GetActorLocation();
    FlightTime += Seconds;
    const bool Grounded = !Bat && FlightTime < 2.f;
    // Large flyers need clearance for their wing strokes.
    const float ExtraHeight = FMath::Max(0.f, GetMesh()->GetRelativeScale3D().Z - 1.f) * 195.f;
    const bool Returning = !Bat && FlightTime > 20.f;
    UAnimSequence* Pose = FlightClip.Get();
    if (Grounded)
    {
        Pose = IdleAnimation;
    }
    else
    {
        if (!Move->IsFlying())
        {
            Move->SetMovementMode(MOVE_Flying);
            Move->MaxFlySpeed = Bat ? 480.f : 580.f;
            Move->MaxAcceleration = 1150.f;
            Move->RotationRate.Yaw = 235.f;
        }
        const float Height = Bat ? 290.f : 480.f + ExtraHeight;
        const float Angle = FlightSign * FlightTime * (Bat ? .82f : .52f);
        const FVector Offset = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0) * (Bat ? 520.f : 850.f);
        FVector Goal = FlightOrigin + Offset;
        Goal.Z += Height + 80.f * FMath::Sin(FlightTime * 1.7f);
        if (Returning)
        {
            Goal = FlightOrigin;
            if (FVector::Dist2D(Here, Goal) > 160.f) Goal.Z += 200.f;
            else if (LandingClip && Here.Z < FlightOrigin.Z + 145.f) Pose = LandingClip;
        }
        else if (!Bat && LiftClip && FlightTime < 2.f + LiftClip->GetPlayLength()) Pose = LiftClip;
        else if (GlideClip && FMath::Fmod(FlightTime, 6.f) > 4.f && FlightTime < 19.f) Pose = GlideClip;
        FHitResult Hit;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ERFlight), false, this);
        FVector Desired = Goal - Here;
        if (!Returning && GetWorld()->SweepSingleByChannel(Hit, Here, Here + Desired.GetSafeNormal() * 240.f,
            FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(35.f), Query))
        {
            Desired = Hit.Normal * 250.f + FVector::UpVector * 290.f;
            if (FlightTime - LastFlightTurn > 2.f)
            {
                FlightSign *= -1.f;
                LastFlightTurn = FlightTime;
            }
        }
        Move->Velocity = FMath::VInterpTo(Move->Velocity, (Desired * 2.8f).GetClampedToMaxSize(Move->MaxFlySpeed), Seconds, 5.f);
        if (Returning && FVector::Dist(Here, FlightOrigin) < 18.f)
        {
            Move->StopMovementImmediately();
            Move->SetMovementMode(MOVE_Walking);
            FlightTime = 0.f;
            Pose = IdleAnimation;
        }
        else if (Returning && FlightTime > 28.f) FlightTime = 3.f;
    }
    CurrentMovementSpeed = Move->Velocity.Size();
    if (Pose && Pose != ActiveClip)
    {
        GetMesh()->PlayAnimation(Pose, Pose != LiftClip && Pose != LandingClip);
        ActiveClip = Pose;
        UE_LOG(LogTemp, Verbose, TEXT("ER Flight %s pose=%s altitude=%.1f"), *CreatureName, *Pose->GetName(), Here.Z-FlightOrigin.Z);
    }
    if (GFrameCounter % 150 == 0)
        UE_LOG(LogTemp, Verbose, TEXT("ER Air %s altitude=%.1f"), *CreatureName, Here.Z-FlightOrigin.Z);
}

void AERCreature::TickSwimming(float Seconds)
{
    // Bounded aquarium motion. CharacterMovement sweeps the capsule without
    // gravity. Open-water navigation will need real water volumes.
    auto* Move = GetCharacterMovement();
    if (!Move || !WalkAnimation) return;
    if (!Move->IsFlying())
    {
        Move->SetMovementMode(MOVE_Flying);
        Move->MaxFlySpeed = FMath::Clamp(WalkSpeed * 1.4f, 85.f, 240.f);
        Move->RotationRate.Yaw = 155.f;
    }
    FlightTime += Seconds;
    const float Radius = FMath::Clamp(SwimRadius, 100.f, 470.f);
    const float Phase = FlightTime * Move->MaxFlySpeed / Radius + FlightOrigin.Y * .002f;
    const bool Bottom = CreatureID == TEXT("Crab") || CreatureID == TEXT("Lobster");
    const FVector Offset(Radius * FMath::Sin(Phase), Radius * .64f * FMath::Cos(Phase),
                         Bottom ? 0.f : 54.f * FMath::Sin(.73f * Phase));
    const FVector Here = GetActorLocation();
    FVector Desired = ((FlightOrigin + Offset - Here)*2.5f).GetClampedToMaxSize(Move->MaxFlySpeed);
    if (CreatureID == TEXT("Tuna") && ActorHasTag(TEXT("ER_Tuna40")))
    {
        if(auto* Ecosystem=GetWorld()->GetSubsystem<UERAquaticSubsystem>())
        {
            Move->MaxFlySpeed=365.f;
            Move->RotationRate.Yaw=94.f;
            Desired=Ecosystem->Guide(this,FlightOrigin,Seconds);
        }
    }
    Move->Velocity = FMath::VInterpTo(Move->Velocity, Desired, Seconds, 4.f);
    // Swimming drives velocity directly, so acceleration-based facing has no heading.
    if ((ActorHasTag(TEXT("ER_Arapaima48")) || ActorHasTag(TEXT("ER_Tuna40"))) &&
        Move->Velocity.SizeSquared2D() > 25.f)
    {
        const FRotator Heading(0, Move->Velocity.Rotation().Yaw, 0);
        SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Heading, Seconds, Move->RotationRate.Yaw));
    }
    CurrentMovementSpeed = Move->Velocity.Size();
    if (ActiveClip != WalkAnimation)
    {
        ActiveClip = WalkAnimation;
        GetMesh()->PlayAnimation(WalkAnimation, true);
    }
    GetMesh()->SetPlayRate(FMath::Clamp(CurrentMovementSpeed / FMath::Max(1.f, WalkSpeed), .45f, 1.75f));
}


bool AERCreature::IsPredatory() const
{
    const FName Id=CreatureID;
    return CreatureType == EERCreatureType::Zombie || Id == TEXT("Velociraptor") || Id == TEXT("TRex") || Id == TEXT("Spinosaurus") ||
        Id == TEXT("Allosaurus") || Id == TEXT("Carnotaurus") || Id == TEXT("Giganotosaurus") ||
        Id == TEXT("Utahraptor") || Id == TEXT("DireWolf") || Id == TEXT("SaberToothCat") ||
        Id == TEXT("Tiger") || Id == TEXT("Leopard") || Id == TEXT("Alligator") ||
        Id == TEXT("Wolf") || Id == TEXT("PackWolf") || Id == TEXT("Lion") || Id == TEXT("Lioness") ||
        Id == TEXT("Crocodile") || Id == TEXT("Barghest") || Id == TEXT("MountainDragon") || Id == TEXT("Griffon");
}

