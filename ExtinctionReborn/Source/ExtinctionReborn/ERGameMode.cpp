#include "ERGameMode.h"
#include "Gameplay/SaveSystem/SWSession.h"
#include "ERLavaBomb.h"
#include "ERAquatic.h"
#include "ERCharacter.h"
#include "ERResourceNode.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "ERCreature.h"
#include "EngineUtils.h"
#include "ERInventoryComponent.h"
#include "ERSurvivalComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shore(TEXT("/Game/ExtinctionReborn/World/SpawnCreek/SpawnShore.SpawnShore"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Flow(TEXT("/Game/ExtinctionReborn/World/SpawnCreek/SpawnFlow.SpawnFlow"));
    CreekBank=Shore.Object;
    CreekFlow=Flow.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Branch(TEXT("/Game/ExtinctionReborn/Effects/Harvest/Twigs.Twigs"));
    FallenWood=Branch.Object;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    DefaultPawnClass = AERCharacter::StaticClass();

    PlayerControllerClass =
        APlayerController::StaticClass();

    HUDClass = AERHUD::StaticClass();

    bStartPlayersAsSpectators = false;
}

void AERGameMode::BeginPlay()
{
    Super::BeginPlay();
    if(auto* Session=Cast<USWSession>(GetGameInstance());Session && GetNetMode()==NM_Standalone && !FParse::Param(FCommandLine::Get(),TEXT("ERCheckSave")) && (GetWorld()->GetMapName().EndsWith(TEXT("ER_MainMenu"))||GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))){
        GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this,Session](){Session->Start(GetWorld());}));
        if(!Session->Active || GetWorld()->GetMapName().EndsWith(TEXT("ER_MainMenu")))return;
    }
    if (GetNetMode() == NM_Standalone)
    {
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            if (!It->ActorHasTag(TEXT("ER_Islands35"))) continue;
            auto* Mesh = Cast<UStaticMeshComponent>(It->GetRootComponent());
            if (!Mesh || !Mesh->GetStaticMesh()) continue;
            const FString Name = Mesh->GetStaticMesh()->GetName();
            for (int32 I=0; I<3; ++I)
            {
                if (Name != FString::Printf(TEXT("SM_ER35_Island%d"), I+1)) continue;
                Mesh->SetCanEverAffectNavigation(false);
                Mesh->SetMobility(EComponentMobility::Movable);
                Mesh->AddTickPrerequisiteActor(this);
                Islands.Add(FDriftIsland{*It, It->GetActorLocation(), I});
            }
        }
    }
    // Legacy maps without saved placements still use the original spawn setup.
    TArray<AActor*> PlacedSpawnObjects;
    UGameplayStatics::GetAllActorsWithTag(this, TEXT("ER_Spawn15"), PlacedSpawnObjects);
    if (GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")) && GetNetMode()==NM_Standalone)
    {
        BeginDayCycle();
        FTimerHandle MeteorTimer;
        GetWorldTimerManager().SetTimer(MeteorTimer,FTimerDelegate::CreateWeakLambda(this,[this, NextAttempt=0., Started=false]() mutable {
            const double Now=GetWorld()->GetTimeSeconds();
            if(Now<NextAttempt) return;
            NextAttempt=Now+(Started?119.9:1.9);
            auto* W=GetWorld();
            auto* PC=W->GetFirstPlayerController();
            if(!PC || !PC->GetPawn()) return;
            const FVector Origin=PC->GetPawn()->GetActorLocation();
            const FRotator Yaw(0,PC->GetControlRotation().Yaw,0);
            const FVector Forward=Yaw.Vector(), Right=Yaw.RotateVector(FVector::RightVector);
            for(int N=0;N<24;++N)
            {
                const double Side=FMath::RandBool()?1.:-1.;
                const double Distance=Origin.Size2D()<25000. ? FMath::FRandRange(30000.,42000.) : FMath::FRandRange(11500.,16500.);
                const FVector Aim=Origin+Forward*Distance+Right*Side*FMath::FRandRange(7200.,9100.);
                if(Aim.Size2D()<26000.)continue;
                FHitResult Ground;
                if(!W->LineTraceSingleByChannel(Ground,Aim+FVector(0,0,35000),Aim-FVector(0,0,45000),ECC_Visibility)
                    || !Ground.GetActor() || !Ground.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"))
                    || Ground.ImpactNormal.Z<.87 || Ground.ImpactPoint.X < -400000) continue;
                FVector End=Ground.ImpactPoint+FVector(0,0,150);
                FVector Start=Origin+Forward*128000.-Right*Side*55000.+FVector(0,0,31000);
                constexpr double Time=10.;
                const FVector Speed=(End-Start)/Time-FVector(0,0,.5*.35*W->GetGravityZ()*Time);
                if(auto* Meteor=W->SpawnActor<AERLavaBomb>(Start,FRotator::ZeroRotator))
                {
                    Started=true;
                    NextAttempt=Now+119.9;
                    Meteor->bMeteor59=true;
                    Meteor->Launch(Speed,185,FMath::RandRange(1,10000));
                    if(GEngine) GEngine->AddOnScreenDebugMessage(590,5,FColor::Orange,TEXT("Meteor incoming | Look up ahead"));
                    UE_LOG(LogTemp,Display,TEXT("METEOR59 entry %s target %s"),*Start.ToString(),*End.ToString());
                }
                break;
            }
        }),1.f,true,1.f);
        const FVector Sites[]={FVector(-355,-64,0),FVector(-432,97,0),FVector(-598,-188,0),FVector(-762,234,0),FVector(-923,-110,0),FVector(-1125,162,0)};
        for (int32 I=0;PlacedSpawnObjects.IsEmpty() && FallenWood && I<UE_ARRAY_COUNT(Sites);++I)
        {
            FHitResult Ground;
            if (!GetWorld()->LineTraceSingleByChannel(Ground,Sites[I]+FVector(0,0,350),Sites[I]-FVector(0,0,350),ECC_Visibility)
                || Ground.ImpactNormal.Z<.9 || FMath::Abs(Ground.ImpactPoint.Z)>45) continue;
            const FTransform Placement(FRotator(0,37*I-24,0),Ground.ImpactPoint);
            auto* Pile=GetWorld()->SpawnActorDeferred<AERResourceNode>(AERResourceNode::StaticClass(),Placement,
                nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if (!Pile) continue;
            Pile->LooseWood=true;
            Pile->MaxResources=Pile->AmountPerGather=5;
            Pile->ResourceMesh->SetStaticMesh(FallenWood);
            Pile->FinishSpawning(Placement);
        }
    }
    if (GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")) && PlacedSpawnObjects.IsEmpty() && CreekBank && CreekFlow && GetNetMode()==NM_Standalone)
    {
        auto* Stream=GetWorld()->SpawnActor<AActor>();
        if (Stream)
        {
            for (auto* Mesh : {CreekBank.Get(),CreekFlow.Get()})
            {
                const bool Bank=Mesh==CreekBank.Get();
                auto* Part=NewObject<UStaticMeshComponent>(Stream,NAME_None,RF_Transient);
                if (Bank) Stream->SetRootComponent(Part);
                else Part->SetupAttachment(Stream->GetRootComponent());
                Part->SetMobility(EComponentMobility::Static);
                Part->SetStaticMesh(Mesh);
                Part->SetCollisionProfileName(Bank?TEXT("BlockAll"):TEXT("NoCollision"));
                Part->SetCastShadow(Bank);
                Part->RegisterComponent();
            }
        }
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(), TEXT("ERCheckSave")))
    {
        FTimerHandle Check;
        GetWorldTimerManager().SetTimer(Check, FTimerDelegate::CreateWeakLambda(this, [this]()
        {
            auto* Player = Cast<AERCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
            if (!Player) { UE_LOG(LogTemp, Error, TEXT("ER save test: no pawn")); return; }
            auto* Bag = Player->InventoryComponent.Get();
            const int32 InitialWood=Bag->GetItemCount(TEXT("Wood"));
            if(!InitialWood) Bag->AddItem(TEXT("Wood"),TEXT("Wood"),2,50);
            auto* Ecology=GetWorld()->GetSubsystem<UERAquaticSubsystem>();
            if(!Ecology) {UE_LOG(LogTemp,Error,TEXT("AQUA46 no subsystem"));return;}
            const FVector Bank(0,15500,0);
            const int32 Stock=Ecology->FishingLimit(Bank);
            Bag->AddItem(TEXT("WovenPack"), TEXT("Pack"), 1, 1);
            if(!Bag->HasBackpack()) Bag->ToggleGear(TEXT("WovenPack"));
            Player->Progression.Experience = 123;
            Player->SurvivalComponent->Thirst = 71.f;
            const int32 Wood = Bag->GetItemCount(TEXT("Wood"));
            const FVector Origin = Player->GetActorLocation();
            const bool bSaved = Player->TransferPlayer(true);
            Ecology->LandCatch(Bank,2);
            const int32 Depleted=Ecology->FishingLimit(Bank);
            Bag->RemoveItem(TEXT("Wood"), 1);
            Player->Progression.Experience = 0;
            Player->SurvivalComponent->Thirst = 32.f;
            Player->SetActorLocation(Origin + FVector(0,0,120));
            const bool bLoaded = Player->TransferPlayer(false);
            const int32 Restored=Ecology->FishingLimit(Bank);
            UE_LOG(LogTemp,Display,TEXT("AQUA46 initialWood=%d wood=%d/%d gear=%d XP=%d Thirst=%.3f distance=%.2f fish=%d/%d/%d"),InitialWood,Wood,Bag->GetItemCount("Wood"),Bag->HasBackpack(),Player->Progression.Experience,Player->SurvivalComponent->Thirst,FVector::Dist(Origin,Player->GetActorLocation()),Stock,Depleted,Restored);
            if (Stock>=2 && Depleted==Stock-2 && Restored==Stock && bSaved && bLoaded && Bag->HasBackpack() && Player->Progression.Experience == 123 &&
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
        TEXT("SurvivalWorld - GameMode Started"));

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            5.0f,
            FColor::Green,
            TEXT("SurvivalWorld - WORLD LOADED")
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

void AERGameMode::BeginDayCycle()
{
    TWeakObjectPtr<UDirectionalLightComponent> Sun;
    TWeakObjectPtr<USkyLightComponent> Sky;
    for (TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
    {
        auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();
        if (Light && Light->Mobility==EComponentMobility::Movable) { Sun=Light; break; }
    }
    for (TActorIterator<ASkyLight> It(GetWorld());It;++It)
    {
        auto* Light=It->FindComponentByClass<USkyLightComponent>();
        if (Light && Light->Mobility==EComponentMobility::Movable) { Sky=Light; break; }
    }
    if (!Sun.IsValid()) return;
    auto* NightSky=GetWorld()->SpawnActor<AActor>();
    if (!NightSky) return;
    auto* Moon=NewObject<UDirectionalLightComponent>(NightSky,NAME_None,RF_Transient);
    NightSky->SetRootComponent(Moon);
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetAtmosphereSunLight(true);
    Moon->SetAtmosphereSunLightIndex(1);
    Moon->SetForwardShadingPriority(-1);
    Moon->SetLightColor(FLinearColor(.38f,.58f,1.f));
    Moon->SetIntensity(0.f);
    Moon->RegisterComponent();
    const auto Original=Sun->GetComponentRotation();
    const float Lux=Sun->Intensity, Ambient=Sky.IsValid()?Sky->Intensity:1.f;
    UE_LOG(LogTemp,Display,TEXT("SKY14 sun=%f sky=%f night visible=%d"),Lux,Ambient,int32(Moon->IsVisible()));
    float Period=1800.f;
#if WITH_EDITOR
    if (GetWorld()->WorldType==EWorldType::PIE && FParse::Param(FCommandLine::Get(),TEXT("ERDay14"))) Period=24.f;
#endif
    GetWorldTimerManager().SetTimer(SkyTimer,FTimerDelegate::CreateWeakLambda(this,[this,Sun,Sky,Original,Lux,Ambient,Period,Moon]()
    {
        if (!Sun.IsValid()) return;
        auto* Session=Cast<USWSession>(GetGameInstance());
        const double Phase=Session && Session->Active && !Session->Cycle ? 1.2 : (GetWorld()->GetTimeSeconds()+(Session?Session->Played:0.))/Period*2.*PI+.29;
        const float Height=FMath::Sin(Phase);
        const float Day=FMath::SmoothStep(-.055f,.29f,Height);
        NightBlend=1.f-FMath::SmoothStep(-.18f,.18f,Height);
        const float Noon=FMath::SmoothStep(.04f,.46f,Height);
        Sun->SetWorldRotation(FRotator(-58.*Height,Original.Yaw+66.*(1.-FMath::Cos(Phase)),0));
        Sun->SetIntensity(Lux*Day);
        Moon->SetWorldRotation(FRotator(-FMath::Max(9.f,-Height*52.f),Original.Yaw+195.+42.*FMath::Cos(Phase),0));
        Moon->SetIntensity(FMath::Clamp(Lux*.075f,.65f,3.0f)*(1.f-Day));
        Sun->SetLightColor(FMath::Lerp(FLinearColor(1.f,.39f,.16f),FLinearColor(1.f,.97f,.92f),Noon));
        if (Sky.IsValid())
        {
            Sky->SetIntensity(Ambient*(.54f+.46f*Day));
            Sky->SetLightColor(FMath::Lerp(FLinearColor(.29f,.44f,.83f),FLinearColor::White,Day));
        }
    }),.1f,true);
}


void AERGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    DriftTime += DeltaSeconds;
    for (const FDriftIsland& Entry : Islands)
    {
        AActor* Island = Entry.Actor.Get();
        if (!Island) continue;
        // Absolute offsets keep every orbit bounded and start at the authored position.
        const double I = Entry.Index;
        const double T = DriftTime * UE_DOUBLE_TWO_PI / (390.0 + 61.0 * I);
        const FVector Offset((4100.0 + I*450.0)*FMath::Sin(T),
            3100.0*FMath::Sin(2.0*T), 185.0*FMath::Sin(5.0*T));
        Island->SetActorLocation(Entry.Origin + Offset.RotateAngleAxis(113.0*I,FVector::UpVector));
    }
}
