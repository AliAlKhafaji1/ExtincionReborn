
#include "ERCreatureAIController.h"
#include "ERCreature.h"
#include "ERCharacter.h"
#include "ERSurvivalComponent.h"
#include "Kismet/GameplayStatics.h"

#include "NavigationSystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

AERCreatureAIController::AERCreatureAIController()
{
    PrimaryActorTick.bCanEverTick = false;

    bAttachToPawn = true;
}

void AERCreatureAIController::OnPossess(
    APawn* InPawn)
{
    Super::OnPossess(InPawn);

    ControlledCreature = Cast<AERCreature>(InPawn);

    if (!IsValid(ControlledCreature))
    {
        return;
    }

    HomeLocation =
        ControlledCreature->GetActorLocation();

    if (InPawn->HasActorBegunPlay())
    {
        StartCreatureAI();
    }
}

void AERCreatureAIController::OnUnPossess()
{
    StopCreatureAI();

    ControlledCreature = nullptr;

    Super::OnUnPossess();
}

void AERCreatureAIController::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    StopCreatureAI();

    Super::EndPlay(EndPlayReason);
}

void AERCreatureAIController::StartCreatureAI()
{
    if (!IsValid(ControlledCreature))
    {
        return;
    }

    if (bCreatureAIActive || !ControlledCreature->IsAlive()) return;
    if ((ControlledCreature->bPreviewAgent || ControlledCreature->CreatureID == TEXT("Wolf")))
        GetPathFollowingComponent()->SetStopMovementOnFinish(false);
    bCreatureAIActive = true;
    bHasArrived = false;

    ControlledCreature->WakeUp();

    if (!ControlledCreature->FlightClip && ControlledCreature->SwimRadius <= 0.f)
    {
        ScheduleNextDecision(2.0f);
        GetWorldTimerManager().SetTimer(SenseTimer, this, &AERCreatureAIController::SensePlayer, .22f, true);
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Creature AI started: %s"),
        *ControlledCreature->CreatureName
    );
}

void AERCreatureAIController::StopCreatureAI()
{
    bCreatureAIActive = false;
    GetWorldTimerManager().ClearTimer(SenseTimer);
    bReacting = false;
    NextHit = NextPath = 0.;

    bMoveInProgress = false;

    GetWorldTimerManager().ClearTimer(
        DecisionTimer
    );

    GetWorldTimerManager().ClearTimer(ProgressTimer);
    StopMovement();

    if (IsValid(ControlledCreature))
    {
        ControlledCreature->StopRunning();
    }
}

void AERCreatureAIController::ScheduleNextDecision(
    float Delay)
{
    if (!bCreatureAIActive)
    {
        return;
    }

    GetWorldTimerManager().ClearTimer(
        DecisionTimer
    );

    GetWorldTimerManager().SetTimer(
        DecisionTimer,
        this,
        &AERCreatureAIController::MakeCreatureDecision,
        FMath::Max(0.1f, Delay),
        false
    );
}

void AERCreatureAIController::MakeCreatureDecision()
{
    if (!bCreatureAIActive ||
        !IsValid(ControlledCreature))
    {
        return;
    }

    if (!ControlledCreature->IsAlive())
    {
        StopCreatureAI();
        return;
    }

    if (bMoveInProgress)
    {
        return;
    }

    if (ControlledCreature->CreatureState == EERCreatureState::Sleeping ||
        ControlledCreature->CreatureState == EERCreatureState::Resting)
    {
        ScheduleNextDecision(1.f);
        return;
    }

    if (bHasArrived && FMath::FRand() <
        FMath::Clamp(RestChance, 0.0f, 1.0f))
    {
        Rest();
    }
    else
    {
        Wander();
    }
}

void AERCreatureAIController::Wander()
{
    if (!bCreatureAIActive ||
        !IsValid(ControlledCreature))
    {
        return;
    }

    UNavigationSystemV1* NavigationSystem =
        FNavigationSystem::GetCurrent<
        UNavigationSystemV1
        >(GetWorld());

    if (!NavigationSystem)
    {
        ScheduleNextDecision(3.0f);
        return;
    }

    const FVector Origin = ControlledCreature->GetActorLocation();
    const float Radius = FMath::Max(100.f, WanderRadius);
    const float StopRadius = FMath::Clamp(AcceptanceRadius, 5.f, Radius * .25f);
    FNavLocation Home;
    if (!NavigationSystem->ProjectPointToNavigation(HomeLocation, Home, FVector(150,150,300)))
    {
        UE_LOG(LogTemp, Verbose, TEXT("ER Wander: waiting for navigation at home"));
        ScheduleNextDecision(3.f);
        return;
    }

    // Prefer forward routes, but allow reversing when surrounded.
    for (int32 Attempt = 0; Attempt < 8; ++Attempt)
    {
        FNavLocation Goal;
        if (!NavigationSystem->GetRandomReachablePointInRadius(Home.Location, Radius, Goal))
            continue;

        const FVector Offset = Goal.Location - Origin;
        const float Distance = Offset.Size2D();
        if (Distance < FMath::Min(400.f, Radius * .6f) ||
            FVector::DistSquared2D(Goal.Location, HomeLocation) > FMath::Square(Radius))
            continue;
        const float Alignment = FVector::DotProduct(
            Offset.GetSafeNormal2D(), ControlledCreature->GetActorForwardVector());
        if (Attempt < 4 && Alignment < 0.f) continue;

        FAIMoveRequest Request(Goal.Location);
        Request.SetUsePathfinding(true);
        Request.SetAllowPartialPath(false);
        Request.SetReachTestIncludesAgentRadius(false);
        Request.SetAcceptanceRadius(StopRadius);
        Request.SetCanStrafe(false);
        const auto Move = MoveTo(Request);
        if (Move.Code != EPathFollowingRequestResult::RequestSuccessful) continue;

        ActiveRequest = Move.MoveId;
        CurrentDestination = Goal.Location;
        bMoveInProgress = true;
        LastPosition = Origin;
        StalledSamples = 0;
        if ((ControlledCreature->bPreviewAgent || ControlledCreature->CreatureID == TEXT("Wolf")) && Distance > 1500.f &&
            Alignment > .6f && ControlledCreature->GetStaminaPercent() > .65f &&
            FMath::FRand() < .25f)
            ControlledCreature->StartRunning();
        GetWorldTimerManager().SetTimer(ProgressTimer, this,
            &AERCreatureAIController::CheckProgress, .5f, true);
        UE_LOG(LogTemp, Verbose, TEXT("ER Wander: %s to %s"), *Origin.ToString(), *CurrentDestination.ToString());
        return;
    }
    ScheduleNextDecision(2.f);
}

void AERCreatureAIController::CheckProgress()
{
    if (!IsValid(ControlledCreature) || !ControlledCreature->IsAlive())
    {
        StopCreatureAI();
        return;
    }
    const FVector Position = ControlledCreature->GetActorLocation();
    StalledSamples = FVector::DistSquared2D(Position, LastPosition) < 25.f ? StalledSamples + 1 : 0;
    LastPosition = Position;
    UE_LOG(LogTemp, Verbose, TEXT("ER Motion: %s speed=%.1f yaw=%.1f"),
        *Position.ToString(), ControlledCreature->CurrentMovementSpeed, ControlledCreature->GetActorRotation().Yaw);
    if (ControlledCreature->bIsRunning && FVector::Dist2D(Position, CurrentDestination) < 450.f)
        ControlledCreature->StopRunning();

    if (StalledSamples >= 5 || ControlledCreature->CreatureState == EERCreatureState::Sleeping ||
        ControlledCreature->CreatureState == EERCreatureState::Resting)
    {
        bMoveInProgress = false;
        GetWorldTimerManager().ClearTimer(ProgressTimer);
        StopMovement();
        ControlledCreature->StopRunning();
        ScheduleNextDecision(1.f);
    }
}

void AERCreatureAIController::Rest()
{
    if (!IsValid(ControlledCreature))
    {
        return;
    }

    bMoveInProgress = false;

    StopMovement();

    ControlledCreature->StartResting();
    UE_LOG(LogTemp, Verbose, TEXT("ER Wander: resting"));

    const float RestDuration =
        FMath::FRandRange(
            MinimumRestTime,
            MaximumRestTime
        );

    GetWorldTimerManager().SetTimer(
        DecisionTimer,
        this,
        &AERCreatureAIController::FinishRest,
        FMath::Max(0.1f, RestDuration),
        false
    );
}

void AERCreatureAIController::FinishRest()
{
    if (!bCreatureAIActive ||
        !IsValid(ControlledCreature))
    {
        return;
    }

    if (!ControlledCreature->IsAlive()) { StopCreatureAI(); return; }
    if (ControlledCreature->CreatureState == EERCreatureState::Resting)
        ControlledCreature->WakeUp();
    bHasArrived = false;
    MakeCreatureDecision();
}

void AERCreatureAIController::OnMoveCompleted(
    FAIRequestID RequestID,
    const FPathFollowingResult& Result)
{
    Super::OnMoveCompleted(
        RequestID,
        Result
    );

    if (!bCreatureAIActive ||
        !bMoveInProgress || RequestID != ActiveRequest)
    {
        return;
    }

    bMoveInProgress = false;

    if (!IsValid(ControlledCreature))
    {
        return;
    }

    ControlledCreature->StopRunning();

    GetWorldTimerManager().ClearTimer(ProgressTimer);
    bHasArrived = Result.IsSuccess();
    UE_LOG(LogTemp, Verbose, TEXT("ER Wander: arrival=%d id=%s"), int32(bHasArrived), *ControlledCreature->CreatureID.ToString());
    if (!bHasArrived) { ScheduleNextDecision(1.f); return; }
    const float WaitDuration =
        FMath::FRandRange(
            MinimumWaitTime,
            MaximumWaitTime
        );

    ScheduleNextDecision(WaitDuration);
}

void AERCreatureAIController::SensePlayer()
{
    auto* C = ControlledCreature.Get();
    if (!IsValid(C) || !C->IsAlive()) { StopCreatureAI(); return; }
    const FName Id = C->CreatureID;
    const bool Prey = Id == TEXT("Deer") || Id == TEXT("Zebra") || Id == TEXT("Pig") || Id == TEXT("Fox") || Id == TEXT("Rabbit") || Id == TEXT("Hare") || Id == TEXT("Giraffe");
    const bool Predator = C->CreatureType == EERCreatureType::Zombie || Id == TEXT("Velociraptor") || Id == TEXT("TRex") || Id == TEXT("Spinosaurus") ||
        Id == TEXT("Allosaurus") || Id == TEXT("Carnotaurus") || Id == TEXT("Giganotosaurus") ||
        Id == TEXT("Utahraptor") || Id == TEXT("DireWolf") || Id == TEXT("SaberToothCat") ||
        Id == TEXT("Tiger") || Id == TEXT("Leopard") || Id == TEXT("Alligator") ||
        Id == TEXT("Wolf") || Id == TEXT("PackWolf") || Id == TEXT("Lion") || Id == TEXT("Lioness") ||
        Id == TEXT("Crocodile") || Id == TEXT("Barghest") || Id == TEXT("MountainDragon") || Id == TEXT("Griffon");
    if (!Prey && !Predator && !bReacting) return;
    auto* Player = Cast<AERCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
    const FVector Here = C->GetActorLocation();
    const float Distance = Player ? FVector::Dist(Here, Player->GetActorLocation()) : BIG_NUMBER;
    const float Radius = Prey ? (bReacting ? 2100.f : 1150.f) : (bReacting ? 2300.f : 1350.f);
    if (!Player || !Player->SurvivalComponent || !Player->SurvivalComponent->IsAlive() ||
        Distance > Radius || (!Prey && !Predator) || C->Needs.Trust >= 50 || !LineOfSightTo(Player))
    {
        if (bReacting)
        {
            bReacting = false;
            StopMovement();
            C->StopRunning();
            ScheduleNextDecision(1.5f);
        }
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    if (!bReacting)
    {
        bReacting = true;
        bMoveInProgress = false;
        GetWorldTimerManager().ClearTimer(DecisionTimer);
        GetWorldTimerManager().ClearTimer(ProgressTimer);
        StopMovement();
        C->WakeUp();
        NextPath = Now;
        NextHit = FMath::Max(NextHit, Now + .75);
        UE_LOG(LogTemp, Log, TEXT("ER Reaction %s %s distance=%.0f"), *C->GetName(), Prey ? TEXT("flee") : TEXT("pursue"), Distance);
    }
    if (Predator && Distance < 155.f)
    {
        StopMovement();
        C->StopRunning();
        const FRotator Facing = (Player->GetActorLocation() - Here).Rotation();
        C->SetActorRotation(FRotator(0, Facing.Yaw, 0));
        if (Now >= NextHit && Player->SurvivalComponent->TryCreatureDamage(6.f))
        {
            NextHit = Now + 2.5;
            UE_LOG(LogTemp, Log, TEXT("ER Contact %s health=%.1f"), *C->CreatureName, Player->SurvivalComponent->Health);
        }
        return;
    }
    C->StartRunning();
    if (Now < NextPath) return;
    NextPath = Now + .85;
    if (Predator)
    {
        if (GetMoveStatus() != EPathFollowingStatus::Moving) MoveToActor(Player, 35.f, true, true, false, nullptr, false);
        return;
    }
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if (!Nav) return;
    FVector Away = (Here - Player->GetActorLocation()).GetSafeNormal2D();
    if (Away.IsNearlyZero()) Away = C->GetActorForwardVector();
    for (float Angle : {0.f, 40.f, -40.f, 75.f, -75.f})
    {
        const FVector Point = Here + Away.RotateAngleAxis(Angle, FVector::UpVector) * 1450.f;
        FNavLocation Safe;
        if (Nav->ProjectPointToNavigation(Point, Safe, FVector(220,220,350)) &&
            FVector::Dist2D(Safe.Location, Player->GetActorLocation()) > Distance + 150.f &&
            MoveToLocation(Safe.Location, 60.f, true, true, false, false, nullptr, false) != EPathFollowingRequestResult::Failed)
            break;
    }
}
