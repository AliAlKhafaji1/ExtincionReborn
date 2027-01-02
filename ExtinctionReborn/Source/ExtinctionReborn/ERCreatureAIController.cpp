
#include "ERCreatureAIController.h"
#include "ERWeatherSubsystem.h"
#include "ERVolcanicVent.h"
#include "ERCreature.h"
#include "ERCharacter.h"
#include "ERSurvivalComponent.h"
#include "Kismet/GameplayStatics.h"

#include "NavigationSystem.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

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
        GetWorldTimerManager().SetTimer(RangeTimer,this,&AERCreatureAIController::UpdateWildlifeRange,.8f,true,FMath::FRandRange(.1f,.8f));
        UpdateWildlifeRange();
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
    GetWorldTimerManager().ClearTimer(RangeTimer);
    RangeBand=-1;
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
    const bool Predator = C->IsPredatory();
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

namespace
{
int32 WildlifeBand(double DistanceCm, int32 Previous)
{
    if (DistanceCm <= 15000 || (Previous == 0 && DistanceCm < 17500)) return 0;
    if (DistanceCm > 55000 || (Previous == 2 && DistanceCm > 50000)) return 2;
    return 1;
}
}

void AERCreatureAIController::UpdateWildlifeRange()
{
    auto* C = ControlledCreature.Get();
    if (!IsValid(C) || !C->IsAlive()) { StopCreatureAI(); return; }
    double Nearest = TNumericLimits<double>::Max();
    for (auto It=GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        const auto* PC=It->Get();
        if (PC && IsValid(PC->GetPawn()))
            Nearest=FMath::Min(Nearest,FVector::Dist(C->GetActorLocation(),PC->GetPawn()->GetActorLocation()));
    }
    const int32 Next=WildlifeBand(Nearest,RangeBand);
    if (Next==RangeBand) return;
    auto& Timers=GetWorldTimerManager();
    const int32 Old=RangeBand;
    RangeBand=Next;
    Timers.ClearTimer(SenseTimer);
    if (Next==2)
    {
        bReacting=false;
        bMoveInProgress=false;
        Timers.ClearTimer(ProgressTimer);
        Timers.ClearTimer(DecisionTimer);
        StopMovement();
        C->StopRunning();
    }
    else
    {
        if (Old==2) ScheduleNextDecision(FMath::FRandRange(.3f,1.2f));
        Timers.SetTimer(SenseTimer,this,&AERCreatureAIController::SensePlayer,Next==0?.22f:1.2f,true);
        if (Old>=0) SensePlayer();
    }
    UE_LOG(LogTemp,Verbose,TEXT("Wild39 %s band %d -> %d"),*C->GetName(),Old,Next);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERWildRangeTest,"ExtinctionReborn.Wildlife.Range",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERWildRangeTest::RunTest(const FString&)
{
    TestEqual(TEXT("Spawn near"),WildlifeBand(1200,-1),0);
    TestEqual(TEXT("Retain near"),WildlifeBand(16000,0),0);
    TestEqual(TEXT("Reduce sensing"),WildlifeBand(18000,0),1);
    TestEqual(TEXT("Retain medium"),WildlifeBand(53000,1),1);
    TestEqual(TEXT("Suspend"),WildlifeBand(56000,1),2);
    TestEqual(TEXT("Stay suspended"),WildlifeBand(53000,2),2);
    TestEqual(TEXT("Resume"),WildlifeBand(50000,2),1);
    TestEqual(TEXT("Teleport home"),WildlifeBand(100,2),0);
    return true;
}
#endif

#include "EngineUtils.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

void UERPlacedWildlifeSubsystem::Tick(float Delta)
{
    Simulate(Delta,(Wait-=Delta)<=0); if(Wait>0) return;
    Wait=.65f;
    auto* W=GetWorld();
    if (!W->GetMapName().EndsWith(TEXT("ER_MainWorld"))) return;
    static const TSet<FName> Allowed={"SK_Lioness_LOD0","SK_Crow","SK_DeerDoe","SK_Elephant","SK_Zebra","SK_Wolf","SK_Hippopotamus","SK_Pig","SK_Crocodile","SK_DeerStag","SK_Lion_LOD0","SK_Rhinoceros","SK_Fox"};
    for(auto I=Details.CreateIterator();I;++I) if(!I.Key().IsValid()) I.RemoveCurrent();
    for(TActorIterator<ASkeletalMeshActor> It(W);It;++It)
    {
        auto* Mesh=It->GetSkeletalMeshComponent();
        if(!Mesh || !Mesh->GetSkeletalMeshAsset() || Mesh->GetAnimationMode()!=EAnimationMode::AnimationSingleNode ||
           !Allowed.Contains(Mesh->GetSkeletalMeshAsset()->GetFName())) continue;
        double Distance=TNumericLimits<double>::Max();
        for(auto P=W->GetPlayerControllerIterator();P;++P)
            if(P->IsValid() && IsValid(P->Get()->GetPawn()))
                Distance=FMath::Min(Distance,FVector::Dist(It->GetActorLocation(),P->Get()->GetPawn()->GetActorLocation()));
        if(Distance==TNumericLimits<double>::Max()) continue;
        auto& Info=Details.FindOrAdd(Mesh);
        if(!It->ActorHasTag("Game58") && W->GetNetMode()==NM_Standalone && Distance<5000.)
        {
            auto* Body=NewObject<UBoxComponent>(*It);
            Body->SetupAttachment(Mesh);
            auto Bounds=Mesh->GetSkeletalMeshAsset()->GetBounds();
            Body->SetRelativeLocation(Bounds.Origin);
            Body->SetBoxExtent(Bounds.BoxExtent*FVector(.78,.78,.85));
            Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Body->SetCollisionResponseToAllChannels(ECR_Ignore);
            Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Body->SetCanEverAffectNavigation(false);
            Body->RegisterComponent();
            It->SetActorEnableCollision(true);
            It->Tags.Add("Game58");
        }
        const int32 Next=WildlifeBand(Distance,Info.Band);
        if(Next==Info.Band) continue;
        if(Info.Band<0) Info.Original=Mesh->GetComponentTickInterval();
        Info.Band=Next;
        Mesh->SetComponentTickInterval(Next==0?Info.Original:FMath::Max(Info.Original,Next==1?.06667f:.2f));
        UE_LOG(LogTemp,Display,TEXT("Wild39 detail %s band %d"),*Mesh->GetSkeletalMeshAsset()->GetName(),Next);
    }
}

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
namespace Life40
{
struct Profile
{
    const TCHAR* Folder;
    const TCHAR* Key;
    const TCHAR* Eat;
    const TCHAR* Rest;
    float FoodHours,WaterHours,Wake,Sleep,Speed;
    bool Hunter=false;
};
const Profile* Get(FName Id)
{
    static const TMap<FName,Profile> P={
        {"SK_DeerDoe",{TEXT("AnimalVarietyPack/DeerStagAndDoe"),TEXT("DeerDoe"),TEXT("IdleGraze"),TEXT("IdleSleep"),3,5,5,22,125}},
        {"SK_DeerStag",{TEXT("AnimalVarietyPack/DeerStagAndDoe"),TEXT("DeerStag"),TEXT("IdleGraze"),TEXT("Sleep"),3.5,5,4,22,130}},
        {"SK_Crow",{TEXT("AnimalVarietyPack/Crow"),TEXT("Crow"),TEXT("EatSomething"),nullptr,2,4,6,19,38}},
        {"SK_Fox",{TEXT("AnimalVarietyPack/Fox"),TEXT("Fox"),nullptr,TEXT("Sleeping"),6,7,17,7,115,true}},
        {"SK_Wolf",{TEXT("AnimalVarietyPack/Wolf"),TEXT("Wolf"),nullptr,TEXT("Sleep"),8,6,16,8,145,true}},
        {"SK_Pig",{TEXT("AnimalVarietyPack/Pig"),TEXT("Pig"),TEXT("SniffleforFood"),TEXT("Rest"),3,4,6,21,86}},
        {"SK_Lion_LOD0",{TEXT("AfricanAnimalsPack/LionAndLioness"),TEXT("Lion"),nullptr,TEXT("Sleeping"),10,7,17,8,145,true}},
        {"SK_Lioness_LOD0",{TEXT("AfricanAnimalsPack/LionAndLioness"),TEXT("Lion"),nullptr,TEXT("Sleeping"),8,7,16,9,142,true}},
        {"SK_Crocodile",{TEXT("AfricanAnimalsPack/Crocodile"),TEXT("Crocodile"),nullptr,TEXT("IdleRest1"),18,9,17,7,66,true}},
        {"SK_Elephant",{TEXT("AfricanAnimalsPack/Elephant"),TEXT("Elephant"),TEXT("IdleLookAroundEat"),nullptr,2,4,4,1,125}},
        {"SK_Hippopotamus",{TEXT("AfricanAnimalsPack/Hippopotamus"),TEXT("Hippopotamus"),TEXT("IdleLookAroundAndEat"),TEXT("Resting"),4,3,18,6,97}},
        {"SK_Zebra",{TEXT("AfricanAnimalsPack/Zebra"),TEXT("Zebra"),TEXT("IdleEat"),nullptr,3,4,5,23,138}},
        {"SK_Rhinoceros",{TEXT("AfricanAnimalsPack/Rhinoceros"),TEXT("Rhinoceros"),TEXT("IdleGraze"),nullptr,4,5,5,23,107}}
    };
    return P.Find(Id);
}
bool Awake(const Profile& P,float Hour)
{
    return P.Wake<P.Sleep ? Hour>=P.Wake && Hour<P.Sleep : Hour>=P.Wake || Hour<P.Sleep;
}
FVector Bank(FVector Pos)
{
    const double y=FMath::Clamp(Pos.Y*.01,-1460.,1460.);
    const double m=FMath::SmoothStep(76.,132.,FMath::Abs(y));
    double pool=0;
    for(int mid:{-1260,-635,-155,155,635,1260})
        pool=FMath::Max(pool,1.-FMath::SmoothStep(12.,55.,FMath::Abs(y-mid)));
    const double x=-23.5+FMath::Lerp(3.9*sin(y*.092)+1.37*sin(y*.21)+.33*sin(y*.6),35*sin(y*.009)+12*sin(y*.023)+3*sin(y*.063),m);
    const double width=FMath::Lerp(4.49+.48*sin(.3*y)+.22*cos(.7*y)+.1*sin(1.5*y),6.6+1.4*sin(y*.049)+.44*sin(y*.17),m)+10*pool;
    return FVector(100*(x+(Pos.X<x*100?-1:1)*(width+.85)),100*y,26+274*m);
}
bool Prey(FName Species,FName Other)
{
    if(Species=="SK_Fox") return Other=="SK_Crow";
    if(Other=="SK_Zebra") return Species!="SK_Wolf";
    return Other=="SK_DeerDoe" || Other=="SK_DeerStag" || Other=="SK_Pig";
}
}
void UERPlacedWildlifeSubsystem::Simulate(float Dt,bool Decide)
{
    using namespace Life40;
    UWorld* W=GetWorld();
    if(Details.IsEmpty()) return;
    if(Decide && !River.IsValid())
        for(TActorIterator<AStaticMeshActor> It(W);It;++It)
        {
            UStaticMesh* M=It->GetStaticMeshComponent()->GetStaticMesh();
            if(M && M->GetFName()=="RiverSurface21"){River=*It;break;}
        }
    float Period=1800;
#if WITH_EDITOR
    if(W->WorldType==EWorldType::PIE && FParse::Param(FCommandLine::Get(),TEXT("ERDay14"))) Period=24;
#endif
    const float Now=W->GetTimeSeconds(), Hours=24.f/Period;
    auto* Climate61=W->GetSubsystem<UERWeatherSubsystem>();
    TOptional<FVector> Danger;
    if(Decide)
        for(TActorIterator<AERVolcanicVent> It(W);It;++It)
            if(!It->ActorHasTag(TEXT("ER_Sea53")) && It->IsErupting()){Danger=It->GetActorLocation();break;}
    for(auto& Pair:Details)
    {
        auto* M=Pair.Key.Get();
        if(!M || !M->GetSkeletalMeshAsset() || !M->GetOwner()) continue;
        const FName Id=M->GetSkeletalMeshAsset()->GetFName();
        const auto* P=Life40::Get(Id);
        if(!P) continue;
        auto& S=Pair.Value;
        auto* A=M->GetOwner(); if(A->ActorHasTag("Dead58")) continue;
        const FVector Loc=A->GetActorLocation();
        if(S.Task.IsNone())
        {
            FRandomStream R(GetTypeHash(A->GetName()));
            S.Home=Loc;
            S.Offset=R.FRandRange(-.75f,.75f);
            S.Food=R.FRandRange(.45f,1.1f);
            S.Water=R.FRandRange(.34f,1.02f);
            S.Task="Idle"; S.Until=Now+R.FRandRange(1.f,8.f);
            if(auto* Node=M->GetSingleNodeInstance()) S.Idle=Node->GetCurrentAsset();
            for(int32 N=0;N<M->GetNumBones();++N)
            {
                FName B=M->GetBoneName(N);
                if(!B.ToString().Contains(TEXT("Head"))) continue;
                FVector L=M->GetComponentTransform().InverseTransformPosition(M->GetSocketLocation(B));
                if(L.Size2D()>3) S.YawOffset=L.Rotation().Yaw;
                break;
            }
        }
        S.Food=FMath::Min(1.5f,S.Food+Dt*Hours/P->FoodHours);
        S.Water=FMath::Min(1.5f,S.Water+Dt*Hours*(Climate61?1.f+Climate61->Dry61*.6f:1.f)/P->WaterHours);
        if(S.Band==2) continue;
        const float Hour=FMath::Fmod(31.1077f+Now*Hours+S.Offset,24.f);
        auto Play=[&](const TCHAR* Name)
        {
            FName Key=Name?FName(Name):NAME_None;
            if(Key==S.Clip) return;
            UAnimationAsset* Clip=S.Idle.Get();
            if(Name)
            {
                FString Path=FString::Printf(TEXT("/Game/%s/Animations/ANIM_%s_%s.ANIM_%s_%s"),P->Folder,P->Key,Name,P->Key,Name);
                if(!Animations.Contains(Path)) Animations.Add(Path,LoadObject<UAnimSequence>(nullptr,*Path));
                if(auto* Anim=Animations.FindRef(Path).Get(); Anim && Anim->GetSkeleton()==M->GetSkeletalMeshAsset()->GetSkeleton()) Clip=Anim;
            }
            if(Clip) M->PlayAnimation(Clip,true);
            S.Clip=Key;
        };
        auto Begin=[&](FName Task,float Time,const TCHAR* Clip,bool Walk=false)
        {
            S.Task=Task;S.Until=Now+Time;S.Moving=Walk;S.Blocked=0;
            Play(Clip);
            UE_LOG(LogTemp,Log,TEXT("LIFE40 %s %s"),*Id.ToString(),*Task.ToString());
        };
        if(Climate61 && Climate61->Burn61>0 && FVector::DistSquared(Loc,Climate61->Fire61)<3000.*3000.)
        {
            if(S.Task!="Flee" || Now>=S.Until)
            {
                S.Goal=Loc+(Loc-Climate61->Fire61).GetSafeNormal2D()*4100.;
                Begin("Flee",6,TEXT("Walk"),true);
                continue;
            }
        }
        const FVector Shore=Bank(Loc);
        const bool AtWater=River.IsValid() && FVector::Dist2D(Loc,Shore)<180 && FMath::Abs(Loc.Z-Shore.Z)<160;
        if(Danger.IsSet() && FVector::DistSquared2D(Loc,Danger.GetValue())<2.25e10 && (S.Task!="Flee" || Now>=S.Until))
        {
            S.Goal=Loc+(Loc-Danger.GetValue()).GetSafeNormal2D()*4600.;
            Begin("Flee",7.f,nullptr,true);
        }
        if(Decide && Now>=S.Until)
        {
            const bool Fed=S.Task=="Eat";
            if(Fed) S.Food=0;
            if(S.Task=="Drink" && AtWater) S.Water=0;
            if(S.Task=="Hunt" || S.Task=="SeekWater" || S.Task=="Flee" || S.Task=="Roam")
            { Begin("Idle",FMath::FRandRange(3.f,8.f),nullptr); continue; }
            if(!Awake(*P,Hour) && S.Water<1.22f && S.Food<1.3f)
            { Begin("Sleep",FMath::Min(42.f,Period*.08f),P->Rest); continue; }
            if(S.Water>=1 && AtWater) {Begin("Drink",5,nullptr);continue;}
            if(S.Water>=1 && S.Food<=S.Water && River.IsValid() && FVector::Dist2D(Loc,Shore)<85000)
            { S.Goal=Bank(Loc+FVector(0,320*S.Offset,0)); Begin("SeekWater",45,TEXT("Walk"),true); }
            else if(S.Food>=1 && P->Hunter)
            {
                float Best=Id=="SK_Crocodile"?1300:3800;
                S.Target.Reset();
                for(auto& Other:Details)
                {
                    auto* O=Other.Key.Get();
                    if(!O || !O->GetSkeletalMeshAsset() || !Prey(Id,O->GetSkeletalMeshAsset()->GetFName())) continue;
                    float D=FVector::Dist(Loc,O->GetComponentLocation());
                    if(D<Best) {Best=D;S.Target=O;}
                }
                if(S.Target.IsValid()) Begin("Hunt",10,Id=="SK_Crocodile"?TEXT("Walk"):TEXT("Run"),true);
                else { S.Goal=S.Home+FMath::VRand()*1100; Begin("Roam",9,TEXT("Walk"),true); }
            }
            else if(S.Food>=1) {Begin("Eat",FMath::FRandRange(6.f,14.f),P->Eat);continue;}
            else if(S.Task=="Idle")
            {
                S.Goal=S.Home+FMath::VRand()*FMath::Min(1200.f,P->Speed*9);
                Begin("Roam",10,TEXT("Walk"),true);
            }
            else Begin("Idle",FMath::FRandRange(5.f,14.f),nullptr);
        }
        if(!S.Moving) continue;
        if(S.Task=="Hunt")
        {
            auto* Target=S.Target.Get();
            if(!Target) {Begin("Idle",6,nullptr);continue;}
            S.Goal=Target->GetComponentLocation();
            const auto Gap=FVector::Dist(Loc,S.Goal);
            if(Gap<150 && !W->LineTraceTestByChannel(Loc+FVector(0,0,45),S.Goal+FVector(0,0,45),ECC_WorldStatic,FCollisionQueryParams(NAME_None,false,A)))
            {Begin("Eat",4,TEXT("Bite"));continue;}
            if(Gap<900 && Decide)
            {
                if(auto* T=Details.Find(Target);T && T->Task!="Flee")
                {
                    T->Task="Flee"; T->Until=Now+5; T->Moving=true;
                    T->Goal=S.Goal+(S.Goal-Loc).GetSafeNormal2D()*2400;
                }
            }
        }
        if(S.Task=="Flee") Play(Id=="SK_Zebra"?TEXT("Gallop"):Id=="SK_Crow"?TEXT("Walk"):TEXT("Run"));
        FVector Direction=(S.Goal-Loc).GetSafeNormal2D();
        if(Now<S.Detour) Direction=Direction.RotateAngleAxis(S.Offset<0?-73.f:73.f,FVector::UpVector);
        if(S.Task=="SeekWater" && AtWater) {Begin("Drink",5,nullptr);continue;}
        if(FVector::Dist2D(Loc,S.Goal)<45 || S.Blocked>1.5f) {Begin("Idle",5,nullptr);continue;}
        if(M->Mobility!=EComponentMobility::Movable) M->SetMobility(EComponentMobility::Movable);
        const float Yaw=Direction.Rotation().Yaw-S.YawOffset;
        const float Turn=FMath::FixedTurn(float(A->GetActorRotation().Yaw),Yaw,130.f*Dt);
        A->SetActorRotation(FRotator(0,Turn,0));
        if(FMath::Abs(FMath::FindDeltaAngleDegrees(Turn,Yaw))>35) continue;
        const bool Fast=(S.Task=="Hunt" && Id!="SK_Crocodile") || S.Task=="Flee";
        const float Step=P->Speed*(Fast?3.f:1.f)*FMath::Min(Dt,.08f);
        FVector Next=Loc+Direction*Step;
        FCollisionQueryParams Q(NAME_None,false,A);
        FHitResult Ground;
        if(W->LineTraceSingleByChannel(Ground,Next+FVector(0,0,48),Next-FVector(0,0,80),ECC_Visibility,Q) &&
           Ground.ImpactNormal.Z>.77 && FMath::Abs(Ground.ImpactPoint.Z-Loc.Z)<25 &&
           !W->LineTraceTestByChannel(Loc+FVector(0,0,55),Next+Direction*45+FVector(0,0,55),ECC_Visibility,Q))
        {
            Next.Z=Ground.ImpactPoint.Z;
            A->SetActorLocation(Next);
            S.Blocked=0;
        }
        else
        {
            S.Blocked+=Dt;
            if(Now>=S.Detour) S.Detour=Now+1.6f;
        }
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERLife40,"ExtinctionReborn.Wildlife.DailyCycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERLife40::RunTest(const FString&)
{
    using namespace Life40;
    TestTrue(TEXT("Wolf awake midnight"),Awake(*Life40::Get("SK_Wolf"),0));
    TestFalse(TEXT("Deer rests midnight"),Awake(*Life40::Get("SK_DeerDoe"),0));
    TestTrue(TEXT("Elephant daytime"),Awake(*Life40::Get("SK_Elephant"),12));
    TestFalse(TEXT("Fox no elephant"),Prey("SK_Fox","SK_Elephant"));
    TestTrue(TEXT("Lion zebra"),Prey("SK_Lion_LOD0","SK_Zebra"));
    TestTrue(TEXT("East bank"),Bank(FVector::ZeroVector).X>-2350);
    TestTrue(TEXT("West bank"),Bank(FVector(-4800,0,0)).X<-2350);
    return true;
}
#endif

