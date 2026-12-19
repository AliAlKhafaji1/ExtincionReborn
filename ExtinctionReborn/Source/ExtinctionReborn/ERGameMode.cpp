#include "ERGameMode.h"
#include "ERCharacter.h"
#include "ERCreature.h"
#include "EngineUtils.h"
#include "ERInventoryComponent.h"
#include "ERSurvivalComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "TimerManager.h"
#include "ERHUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "UnrealClient.h"

AERGameMode::AERGameMode()
{
    DefaultPawnClass = AERCharacter::StaticClass();

    PlayerControllerClass =
        APlayerController::StaticClass();

    HUDClass = AERHUD::StaticClass();

    bStartPlayersAsSpectators = false;
}

void AERGameMode::BeginPlay()
{
    Super::BeginPlay();
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(), TEXT("ERCheckSave")))
    {
        FTimerHandle Check;
        GetWorldTimerManager().SetTimer(Check, FTimerDelegate::CreateWeakLambda(this, [this]()
        {
            auto* Player = Cast<AERCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
            if (!Player) { UE_LOG(LogTemp, Error, TEXT("ER save test: no pawn")); return; }
            auto* Bag = Player->InventoryComponent.Get();
            Bag->AddItem(TEXT("WovenPack"), TEXT("Pack"), 1, 1);
            Bag->ToggleGear(TEXT("WovenPack"));
            Player->Progression.Experience = 123;
            Player->SurvivalComponent->Thirst = 71.f;
            const int32 Wood = Bag->GetItemCount(TEXT("Wood"));
            const FVector Origin = Player->GetActorLocation();
            const bool bSaved = Player->TransferPlayer(true);
            Bag->RemoveItem(TEXT("Wood"), 1);
            Player->Progression.Experience = 0;
            Player->SurvivalComponent->Thirst = 32.f;
            Player->SetActorLocation(Origin + FVector(0,0,120));
            const bool bLoaded = Player->TransferPlayer(false);
            if (bSaved && bLoaded && Bag->HasBackpack() && Player->Progression.Experience == 123 &&
                Bag->GetItemCount(TEXT("Wood")) == Wood && Wood > 0 &&
                Player->SurvivalComponent->Thirst == 71.f && Player->GetActorLocation().Equals(Origin, 5.f))
            {
                UE_LOG(LogTemp, Log, TEXT("ER save test: PASS"));
            }
            else { UE_LOG(LogTemp, Error, TEXT("ER save test: FAIL")); }
        }), 2.f, false);
    }
#endif
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("ERWildlife"))) StartWildlifePreview();
#endif

    UE_LOG(LogTemp, Log,
        TEXT("Extinction Reborn - GameMode Started"));

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            5.0f,
            FColor::Green,
            TEXT("EXTINCTION REBORN - WORLD LOADED")
        );
    }
}

#if !UE_BUILD_SHIPPING
void AERGameMode::StartWildlifePreview()
{
    if (PreviewCount == 3 || GetWorldTimerManager().IsTimerActive(PreviewTimer)) return;
    PreviewAttempts = 0;
    GetWorldTimerManager().SetTimer(PreviewTimer, this, &AERGameMode::TrySpawnPreview, .45f, true);
}

void AERGameMode::TrySpawnPreview()
{
    if (++PreviewAttempts > 30 || PreviewCount >= 3)
    {
        GetWorldTimerManager().ClearTimer(PreviewTimer);
        UE_LOG(LogTemp, Log, TEXT("ER Preview: %d/3 spawned"), PreviewCount);
        return;
    }
    auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if (!Nav) return;
    FNavLocation Home;
    bool bReady = false;
    for (TActorIterator<AERCreature> It(GetWorld()); It; ++It)
    {
        if (It->CreatureID == TEXT("Wolf") &&
            Nav->ProjectPointToNavigation(It->GetActorLocation(), Home, FVector(150,150,300)))
        {
            bReady = true;
            break;
        }
    }
    if (!bReady) return;
    FNavLocation Ground;
    bool bInView = false;
    if (const auto* Player = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        const FVector Target = Player->GetActorLocation() + Player->GetActorForwardVector() * 600.f +
            Player->GetActorRightVector() * ((PreviewCount - 1) * 270.f);
        bInView = Nav->ProjectPointToNavigation(Target, Ground, FVector(85,85,200)) &&
            FVector::Dist2D(Ground.Location, Player->GetActorLocation()) > 350.f;
    }
    if (!bInView && (!Nav->GetRandomReachablePointInRadius(Home.Location, 1250.f, Ground) ||
        FVector::Dist2D(Home.Location, Ground.Location) < 280.f)) return;
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return;
    const auto* Observer = UGameplayStatics::GetPlayerPawn(this, 0);
    const float Yaw = Observer ? Observer->GetActorRotation().Yaw : 0.f;
    const FTransform Spawn(FRotator(0,Yaw + (PreviewCount == 0 ? 112.f : -112.f),0),
        Ground.Location + FVector(0,0,100));
    auto* Creature = GetWorld()->SpawnActorDeferred<AERCreature>(AERCreature::StaticClass(), Spawn,
        nullptr, nullptr, ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
    if (!Creature) return;
    static const FName Ids[] = {TEXT("Deer"), TEXT("Velociraptor"), TEXT("ZombieWalker")};
    Creature->CreatureID = Ids[PreviewCount];
    Creature->bPreviewAgent = true;
    static const TCHAR* Names[] = {TEXT("Stag"), TEXT("Raptor"), TEXT("Walker")};
    const FString Model = Names[PreviewCount];
    const FString Base = FString::Printf(TEXT("/Game/ExtinctionReborn/Creatures/FaunaA/%s/%s/SkeletalMeshes/"), *Model, *Model);
    auto* Skin = LoadObject<USkeletalMesh>(nullptr, *(Base + Model + TEXT(".") + Model));
    auto Clip = [&](const TCHAR* Gait)
    {
        const FString Id = Model + Model + Gait;
        return LoadObject<UAnimSequence>(nullptr, *(Base + Id + TEXT(".") + Id));
    };
    auto* Idle = Clip(TEXT("Idle"));
    auto* Walk = Clip(TEXT("Walk"));
    auto* Run = Clip(TEXT("Run"));
    const bool bRigged = Skin && Idle && Walk && Run && Idle->GetSkeleton() == Skin->GetSkeleton() &&
        Walk->GetSkeleton() == Skin->GetSkeleton() && Run->GetSkeleton() == Skin->GetSkeleton();
    if (bRigged)
    {
        Creature->IdleAnimation = Idle;
        Creature->WalkAnimation = Walk;
        Creature->RunAnimation = Run;
        Creature->WalkClipSpeed = PreviewCount == 2 ? 60.f : 76.f;
        Creature->RunClipSpeed = (PreviewCount == 2 ? 100.f : 116.f) / Run->GetPlayLength();
        Creature->GetMesh()->SetSkeletalMesh(Skin);
        Creature->GetMesh()->SetRelativeLocation(FVector(0,0,-98));
    }
    Creature->FinishSpawning(Spawn);
    if (!IsValid(Creature)) return;

    if (bRigged)
    {
        UE_LOG(LogTemp, Log, TEXT("ER rig: %s bones=%d inView=%d"), *Model, Creature->GetMesh()->GetNumBones(), int32(bInView));
        ++PreviewCount;
        if (PreviewCount == 3 && FParse::Param(FCommandLine::Get(), TEXT("ERPhotoTest")))
        {
            FTimerHandle Capture;
            GetWorldTimerManager().SetTimer(Capture, []()
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("FaunaA/FirstLook.png"), false, false);
            }, .35f, false);
        }
        return;
    }
    UE_LOG(LogTemp, Warning, TEXT("ER rig missing: %s"), *Model);
    // Simple original silhouettes in centimetres. Only the capsule affects movement.
    auto Part = [Creature, Cube](FVector Offset, FVector Size, float Pitch = 0.f)
    {
        auto* Piece = NewObject<UStaticMeshComponent>(Creature);
        Piece->SetupAttachment(Creature->GetRootComponent());
        Piece->SetStaticMesh(Cube);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetRelativeTransform(FTransform(FRotator(Pitch,0,0), Offset, Size / 100.f));
        Piece->RegisterComponent();
    };
    for (int32 Side : {-1,1})
    {
        Part(FVector(PreviewCount == 0 ? -38 : 0, Side*14,-57), FVector(14,12,74));
        if (PreviewCount == 0) Part(FVector(38,Side*14,-57), FVector(14,12,74));
        if (PreviewCount == 2) Part(FVector(25,Side*27,31), FVector(65,13,13), -20);
    }
    if (PreviewCount == 2)
    {
        Part(FVector(0,0,12), FVector(30,46,80));
        Part(FVector(4,0,68), FVector(26,26,30));
    }
    else
    {
        Part(FVector(0,0,-5), FVector(108,40,44));
        Part(FVector(52,0,25), FVector(68,23,23), PreviewCount == 0 ? 65 : 42);
        Part(FVector(76,0,54), FVector(42,22,22));
        if (PreviewCount == 1) Part(FVector(-97,0,-8), FVector(100,14,14), 10);
        else for (int32 Side : {-1,1}) Part(FVector(62,Side*9,70), FVector(8,6,16));
    }
    ++PreviewCount;
}
#endif
