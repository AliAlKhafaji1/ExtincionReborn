#include "ERCharacter.h"
#include "Materials/MaterialInterface.h"
#include "ERCraftingComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#if WITH_EDITOR
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "UnrealClient.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#endif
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Bark(TEXT("/Game/ExtinctionReborn/Effects/Harvest/BarkSliver.BarkSliver"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Rock(TEXT("/Game/ExtinctionReborn/Effects/Harvest/RockFlake.RockFlake"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Leaf(TEXT("/Game/ExtinctionReborn/Effects/Harvest/FernTip.FernTip"));
    HarvestMeshes={Bark.Object,Rock.Object,Leaf.Object};
    EquipmentView=CreateDefaultSubobject<UEREquipmentView>(TEXT("EquipmentView"));

    GetCapsuleComponent()->InitCapsuleSize(
        42.0f, 96.0f
    );

    // Unreal restores the class default mesh offset on both crouch transitions.
    GetMesh()->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    GetCharacterMovement()->SetCrouchedHalfHeight(68.f);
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
    // Ground projection belongs on terrain and standing trunks.
    for (auto* Part : TInlineComponentArray<UMeshComponent*>(this))
        Part->SetReceivesDecals(false);
#if WITH_DEV_AUTOMATION_TESTS
    if (GetWorld()->WorldType==EWorldType::PIE && FParse::Param(FCommandLine::Get(),TEXT("ERRiver21")))
    {
        FTimerHandle Probe;
        GetWorldTimerManager().SetTimer(Probe,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
            {
                if (!It->ActorHasTag(TEXT("ER_LilyPool"))) continue;
                auto* Bag=NewObject<UERInventoryComponent>();
                Bag->InventorySlots.SetNum(8);
                Bag->HotbarSlots.Init(NAME_None,10);
                const bool Blocked=!It->GatherResource(Bag);
                Bag->AddItem("FishingRod",TEXT("Fishing Rod"),1,1);
                Bag->AssignHotbarItem(0,"FishingRod");
                Bag->SelectHotbarSlot(0);
                const bool Caught=It->GatherResource(Bag);
                UE_LOG(LogTemp,Display,TEXT("RIVER21 blocked=%d caught=%d fish=%d rod=%d"),Blocked,Caught,Bag->GetItemCount("Fish"),Bag->GetHotbarItem(0).Durability);
                return;
            }
        }),2.f,false);
    }
    if (GetWorld()->WorldType==EWorldType::PIE && FParse::Param(FCommandLine::Get(),TEXT("ERFirstPick20")))
    {
        FTimerHandle Probe;
        GetWorldTimerManager().SetTimer(Probe,FTimerDelegate::CreateWeakLambda(this,[this]()
        {
            auto* Bag=NewObject<UERInventoryComponent>();
            Bag->InventorySlots.SetNum(12);
            Bag->HotbarSlots.Init(NAME_None,10);
            auto* Craft=NewObject<UERCraftingComponent>();
            Craft->InitializeRecipes();
            AERResourceNode* Rock=nullptr;
            for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
            {
                if (It->GetActorLocation().Size2D()>1700) continue;
                if (It->NeedsPickaxe()) Rock=*It;
                else if ((It->LooseStone && Bag->GetItemCount("Stone")<10) ||
                         (It->LooseWood && Bag->GetItemCount("Wood")<15) ||
                         (It->GetResourceID()=="Fiber" && Bag->GetItemCount("Fiber")<5))
                    It->GatherResource(Bag);
            }
            if (!Rock) { UE_LOG(LogTemp,Error,TEXT("GROVE20 no rock")); return; }
            const int32 Start=Rock->RemainingResources;
            const bool Blocked=!Rock->GatherResource(Bag) && Rock->RemainingResources==Start;
            UE_LOG(LogTemp,Display,TEXT("GROVE20 blocked=%d wood=%d stone=%d fiber=%d"),Blocked,Bag->GetItemCount("Wood"),Bag->GetItemCount("Stone"),Bag->GetItemCount("Fiber"));
            const bool Made=Craft->CraftItem("StonePickaxe",Bag);
            const bool Unselected=!Rock->GatherResource(Bag);
            Bag->AssignHotbarItem(0,"StonePickaxe");
            Bag->SelectHotbarSlot(0);
            const bool Mined=Rock->GatherResource(Bag);
            UE_LOG(LogTemp,Display,TEXT("GROVE20 crafted=%d unselectedBlocked=%d mined=%d delta=%d wearLeft=%d"),Made,Unselected,Mined,Start-Rock->RemainingResources,Bag->GetHotbarItem(0).Durability);
        }),2.f,false);
    }
#endif
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("ERH1Field")))
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,this,&AERCharacter::CheckFieldEquipment,3.f,false);
    }
#endif
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("ERFoundationTest")))
    {
        FTimerHandle H2Handle;
        GetWorldTimerManager().SetTimer(H2Handle,this,&AERCharacter::TestFoundation,3.f,false);
    }
#endif

    GetCharacterMovement()->MaxWalkSpeed =
        WalkSpeed;

    GetCharacterMovement()->MaxWalkSpeedCrouched =
        CrouchSpeed;

    UpdateCamera();
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("ERStarterItems"))) AddTestItems();
#endif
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

    CancelFoundation();
    if (InventoryComponent) InventoryComponent->PackStations();
    Super::EndPlay(EndPlayReason);
}

// ====================================
// TICK
// ====================================

void AERCharacter::OnStartCrouch(float Adjust,float Scaled)
{
    Super::OnStartCrouch(Adjust,Scaled);
    UpdateStanceView(0);
}
void AERCharacter::OnEndCrouch(float Adjust,float Scaled)
{
    Super::OnEndCrouch(Adjust,Scaled);
    UpdateStanceView(0);
}
void AERCharacter::UpdateStanceView(float Delta)
{
    // Cancel instantaneous capsule resizing. Match the ten-frame lower/rise clips.
    StancePhase=FMath::Clamp(StancePhase+(bIsCrouched?3.f:-3.f)*Delta,0.f,1.f);
    const float Shift=GetClass()->GetDefaultObject<AERCharacter>()->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()
        -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-46.f*FMath::SmoothStep(0.f,1.f,StancePhase);
    FirstPersonCamera->SetRelativeLocation(FVector(0,0,64+Shift));
    CameraBoom->SetRelativeLocation(FVector(0,0,60+Shift));
}

void AERCharacter::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    // Keep auto exposure from lifting moonlit terrain back to daytime brightness.
    if (const auto* Mode=GetWorld()->GetAuthGameMode<AERGameMode>(); Mode && Mode->NightBlend>0.f)
    {
        auto& View=OutResult.PostProcessSettings;
        View.bOverride_AutoExposureBias=true;
        View.AutoExposureBias-=3.65f*Mode->NightBlend;
        OutResult.PostProcessBlendWeight=FMath::Max(OutResult.PostProcessBlendWeight,Mode->NightBlend);
    }
    const auto* Water=GetPhysicsVolume();
    const bool CameraWet=Water && Water->bWaterVolume && Water->EncompassesPoint(OutResult.Location);
    SubmersionBlend=FMath::FInterpConstantTo(SubmersionBlend,CameraWet?1.f:0.f,DeltaTime,5.f);
    if (SubmersionBlend<=0.f) return;
    if (!WaterOptics)
    {
        WaterOptics=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ExtinctionReborn/World/Aquatic45/M_ER45_Underwater.M_ER45_Underwater"));
    }
    if (WaterOptics) OutResult.PostProcessSettings.AddBlendable(WaterOptics.Get(),SubmersionBlend);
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
    UpdateStanceView(DeltaTime);
    UpdateFieldEquipment(DeltaTime);
    if (EquipmentView && IsLocallyControlled()) EquipmentView->Sync(InventoryComponent,bFirstPerson);
#if WITH_EDITOR
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled() && InventoryComponent &&
        FParse::Param(FCommandLine::Get(),TEXT("ERDay14")) && GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))
    {
        const double Age=GetWorld()->GetTimeSeconds();
        auto Once=[this,Age](FName Key,double At)
        {
            if (Age<At || Tags.Contains(Key)) return false;
            Tags.Add(Key); return true;
        };
        auto Photo=[](FString Label)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14")/(Label+TEXT(".png"))),false,false);
        };
        auto* Bag=InventoryComponent.Get();
        if (Once("TwigAim",2))
        {
            UE_LOG(LogTemp,Display,TEXT("CHECK14 start grams %d"),Bag->WeightGrams());
            if (!bFirstPerson) ToggleCamera();
            Controller->SetControlRotation((FVector(-355,-64,12)-FirstPersonCamera->GetComponentLocation()).Rotation());
        }
        if (Once("TwigShot",2.65)) Photo("TwigView");
        if (Once("TwigTake",3)) Interact();
        if (Once("TreeAim",4))
        {
            UE_LOG(LogTemp,Display,TEXT("CHECK14 loose %d"),Bag->GetItemCount("Wood"));
            SetActorLocation(FVector(-883,-590,110),false,nullptr,ETeleportType::TeleportPhysics);
            Controller->SetControlRotation(FRotator(-23,0,0));
        }
        if (Once("BareHands",4.45)) Interact();
        if (Once("Chop",5.2))
        {
            UE_LOG(LogTemp,Display,TEXT("CHECK14 bare hands %d"),Bag->GetItemCount("Wood"));
            for (FName Id:TArray<FName>{"StoneAxe","MetalPickaxe","MetalAxe","StonePickaxe","Shovel","FishingRod","BuildingHammer","Flashlight","Binoculars"})
            {
                const int32 Slot=Bag->InventorySlots.IndexOfByPredicate([](const FERInventoryItem& V){return V.IsEmpty();});
                Bag->AddItem(Id,Id.ToString(),1,1);
                Bag->AssignInventorySlotToHotbar(Slot,Slot-1);
            }
            Bag->SelectHotbarSlot(0);
            for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                if (It->NeedsAxe() && GetDistanceTo(*It)<250)
                {
                    for (int32 I=0;I<24;++I) if (!It->GatherResource(Bag)) break;
                    UE_LOG(LogTemp,Display,TEXT("CHECK14 remaining %d wear %d"),It->RemainingResources,Bag->GetHotbarItem(0).Durability);
                }
        }
        if (Once("BarShot",6)) Photo("Bar");
        if (Once("Hit14",6.3)) PrimaryStrike();
        if (Once("Chip14",6.95)) Photo("Fragments");
        if (Once("Look14",7.25))
        {
            UE_LOG(LogTemp,Display,TEXT("CHECK14 wood=%d axe=%d active=%s mass=%d"),Bag->GetItemCount("Wood"),Bag->GetItemCount("StoneAxe"),*Bag->GetHotbarItemID(0).ToString(),Bag->WeightGrams());
            SetActorLocation(FVector(-340,-1360,120),false,nullptr,ETeleportType::TeleportPhysics);
            Controller->SetControlRotation(FRotator(-5,77,0));
        }
        if (Once("Landed14",9.7)) Photo("Landed");
        if (Once("Dusk14",10.9)) Photo("Sunset");
        if (Once("Rest14",13.5)) Photo("Rest");
        if (Once("Night14",17)) Photo("Night");
        if (Once("Gone14",22.2)) Photo("Gone");
        if (Once("Bag14",40.2)) OpenInventory();
        if (Once("BagPhoto14",41.3)) FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14/Inventory.png")),true,false);
        if (Age>24 && Age<40)
        {
            if (bFirstPerson) ToggleCamera();
            const int32 Step=int32(Age-24.);
            Move->MaxWalkSpeed=Step<8?450.f:140.f;
            const double Angle=(Step+1)*PI/4;
            if (Once(FName(*FString::Printf(TEXT("Dir%d"),Step)),24+Step))
            {
                SetActorLocation(FVector(40,-2500,110),false,nullptr,ETeleportType::TeleportPhysics);
                Controller->SetControlRotation(FRotator(-7,0,0));
            }
            AddMovementInput(FVector(FMath::Cos(Angle),FMath::Sin(Angle),0));
            if (Once(FName(*FString::Printf(TEXT("Snap%d"),Step)),24.78+Step))
            {
                if (auto* Node=GetMesh()->GetSingleNodeInstance())
                    UE_LOG(LogTemp,Display,TEXT("DIR14 %d %s %s"),Step,*GetNameSafe(Node->GetCurrentAsset()),*GetVelocity().ToString());
                Photo(FString::Printf(TEXT("Dir%d"),Step));
            }
        }
    }
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled() && InventoryComponent &&
        FParse::Param(FCommandLine::Get(),TEXT("ERHarvestPIE")) && GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))
    {
        const double Time=GetWorld()->GetTimeSeconds()-3;
        if (Time>-1.1 && Time<0 && !Tags.Contains("Creek13"))
        {
            Tags.Add("Creek13");
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Grip13/Creek.png")),false,false);
        }
        if (Time>21.3 && !Tags.Contains("Bank13"))
        {
            Tags.Add("Bank13");
            SetActorLocation(FVector(-1490,0,125),false,nullptr,ETeleportType::TeleportPhysics);
            Controller->SetControlRotation(FRotator(-14,148,0));
        }
        if (Time>22.4 && !Tags.Contains("Flow13"))
        {
            Tags.Add("Flow13");
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Grip13/Bank.png")),false,false);
        }
        if (Time>=0 && Time<21)
        {
            const int32 Step=int32(Time/7);
            const double T=Time-7*Step;
            const FName Id=Step==0?"Fiber":Step==1?"Stone":"Wood";
            auto Once=[&](const FString& Suffix)
            {
                const FName Key(*(Id.ToString()+Suffix));
                if (Tags.Contains(Key)) return false;
                Tags.Add(Key);
                return true;
            };
            if (Once(TEXT("_aim")))
            {
                if (!bFirstPerson) ToggleCamera();
                AERResourceNode* Target=nullptr;
                for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                    if (!It->IsLoose() && It->GetResourceID()==Id && It->IsAvailable() && (!Target || GetDistanceTo(*It)<GetDistanceTo(Target))) Target=*It;
                if (Target)
                {
                    const FVector Base=Target->GetActorLocation();
                    UE_LOG(LogTemp,Display,TEXT("HARVEST13 %s base=%s pawn=%d visibility=%d"),*Id.ToString(),*Base.ToString(),
                        int32(Target->ResourceMesh->GetCollisionResponseToChannel(ECC_Pawn)),int32(Target->ResourceMesh->GetCollisionResponseToChannel(ECC_Visibility)));
                    SetActorLocation(Base+FVector(-149,0,97),false,nullptr,ETeleportType::TeleportPhysics);
                    const FVector Aim=Step==2?Base+FVector(0,0,100):Target->ResourceMesh->Bounds.Origin;
                    Controller->SetControlRotation((Aim-FirstPersonCamera->GetComponentLocation()).Rotation());
                    if (Step)
                    {
                        const FName Tool=Step==1?"MetalPickaxe":"MetalAxe";
                        InventoryComponent->AddItem(Tool,Tool.ToString(),1,1);
                        InventoryComponent->AssignHotbarItem(Step,Tool);
                        InventoryComponent->SelectHotbarSlot(Step);
                    }
                }
            }
            if (T>.8 && Once(TEXT("_hit"))) { if (Step) PrimaryStrike(); else Interact(); }
            if (T>(Step?1.38:1.04) && Once(TEXT("_shot")))
            {
                UE_LOG(LogTemp,Display,TEXT("HARVEST13 %s count=%d"),*Id.ToString(),InventoryComponent->GetItemCount(Id));
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14")/(Id.ToString()+TEXT(".png"))),false,false);
            }
            if (T>1.6 && Once(TEXT("_final")))
            {
                for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                {
                    if (It->IsLoose() || It->GetResourceID()!=Id || GetDistanceTo(*It)>300) continue;
                    UE_LOG(LogTemp,Display,TEXT("BREAK13 %s partial=%s"),*Id.ToString(),*GetNameSafe(It->ResourceMesh->GetStaticMesh()));
                    // Drain through the real inventory path. Remove only newly gained units in this isolated PIE session.
                    if (Step!=2) InventoryComponent->SelectHotbarSlot(0);
                    const int32 Unit=FMath::Max(1,It->AmountPerGather)*(Step==2?3:1);
                    for (int32 N=0;N<100 && It->RemainingResources>Unit;++N)
                    {
                        const int32 Before=InventoryComponent->GetItemCount(Id);
                        if (!It->GatherResource(InventoryComponent)) break;
                        InventoryComponent->RemoveItem(Id,InventoryComponent->GetItemCount(Id)-Before);
                        UE_LOG(LogTemp,Display,TEXT("STAGE13 %s amount=%d mesh=%s"),*Id.ToString(),It->RemainingResources,
                            *GetNameSafe(It->ResourceMesh->GetStaticMesh()));
                    }
                    InventoryComponent->SelectHotbarSlot(Step);
                    It->RespawnTime=3.6f;
                    if (Step!=2) Controller->SetControlRotation((It->ResourceMesh->Bounds.Origin-FirstPersonCamera->GetComponentLocation()).Rotation());
                }
            }
            if (T>1.79 && Once(TEXT("_low")))
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14")/(Id.ToString()+TEXT("Last.png"))),false,false);
            if (T>1.91 && Once(TEXT("_last"))) { if (Step) PrimaryStrike(); else Interact(); }
            for (const double At : {2.65,3.54,6.42})
            {
                const FString Key=FString::FromInt(int32(At*100));
                if (T>At && Once(Key))
                {
                    for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                        if (!It->IsLoose() && It->GetResourceID()==Id && GetDistanceTo(*It)<300)
                            UE_LOG(LogTemp,Display,TEXT("BREAK13 %s %s amount=%d collision=%d mesh=%s"),*Id.ToString(),*Key,It->RemainingResources,
                                int32(It->GetActorEnableCollision()),*GetNameSafe(It->ResourceMesh->GetStaticMesh()));
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14")/(Id.ToString()+Key+TEXT(".png"))),false,false);
                }
            }
        }
    }
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled() && InventoryComponent &&
        FParse::Param(FCommandLine::Get(),TEXT("ERPackPIE")) && GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))
    {
        const double T=GetWorld()->GetTimeSeconds();
        auto Mark=[this,T](FName Key,double When)
        {
            if (T<When || Tags.Contains(Key)) return false;
            Tags.Add(Key);
            return true;
        };
        if (Mark("PackStart",1))
        {
            if (bFirstPerson) ToggleCamera();
            Controller->SetControlRotation(FRotator(-7,100,0));
        }
        if (Mark("PackLow",2)) StartCrouch();
        if (Mark("PackRise",4.4)) StopCrouch();
        if ((T>3 && T<4) || (T>6 && T<9.5))
        {
            Move->MaxWalkSpeedCrouched=90.f;
            Move->MaxWalkSpeed=T<7.2?140.f:T<8.4?450.f:850.f;
            AddMovementInput(GetActorForwardVector(),1.f);
        }
        if (Mark("AbortDrop12",5.25))
        {
            InventoryComponent->AddItem("MetalPickaxe",TEXT("Metal pickaxe"),1,1);
            const int32 Slot=InventoryComponent->InventorySlots.IndexOfByPredicate([](const FERInventoryItem& I){return I.ItemID=="MetalPickaxe";});
            if (Slot!=INDEX_NONE) InventoryComponent->DropStack(Slot);
            PickupStack();
            SetActorLocation(GetActorLocation()+GetActorForwardVector()*500,false,nullptr,ETeleportType::TeleportPhysics);
        }
        if (Mark("CheckAbort12",5.9))
            UE_LOG(LogTemp,Display,TEXT("PACK12 cancelled pickup inventory=%d ground=%d"),InventoryComponent->GetItemCount("MetalPickaxe"),InventoryComponent->Ground.Num());
        if (Mark("Drop12",10.2))
        {
            InventoryComponent->AddItem("MetalPickaxe",TEXT("Metal pickaxe"),1,1);
            const int32 Slot=InventoryComponent->InventorySlots.IndexOfByPredicate([](const FERInventoryItem& I){return I.ItemID=="MetalPickaxe";});
            if (Slot!=INDEX_NONE) InventoryComponent->DropStack(Slot);
        }
        if (Mark("Grab12",10.5)) PickupStack();
        if (Mark("CheckGrab12",10.8) || Mark("CheckLater12",11.3))
            UE_LOG(LogTemp,Display,TEXT("PACK12 pickup t=%.2f inventory=%d"),T,InventoryComponent->GetItemCount("MetalPickaxe"));
        if (Mark("Stone12",16.8))
        {
            AERResourceNode* Rock=nullptr;
            for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                if (It->GetResourceID()=="Stone" && It->IsAvailable() && (!Rock || GetDistanceTo(*It)<GetDistanceTo(Rock))) Rock=*It;
            if (Rock)
            {
                const FVector Base=Rock->GetActorLocation();
                SetActorLocation(Base+FVector(-182,0,96),false,nullptr,ETeleportType::TeleportPhysics);
                Controller->SetControlRotation(FRotator(-29,0,0));
            }
            InventoryComponent->AddItem("StonePickaxe",TEXT("Stone pickaxe"),1,1);
            InventoryComponent->AssignHotbarItem(2,"StonePickaxe");
            InventoryComponent->SelectHotbarSlot(2);
        }
        if (Mark("Chip12",17.9))
        {
            UE_LOG(LogTemp,Display,TEXT("PACK12 stone before=%d"),InventoryComponent->GetItemCount("Stone"));
            PrimaryStrike();
        }
        if (Mark("Cross12",19.1)) AlternateStrike();
        if (Mark("CrossCheck12",20.05))
            UE_LOG(LogTemp,Display,TEXT("PACK12 side after=%d durability=%d"),InventoryComponent->GetItemCount("Stone"),InventoryComponent->GetHotbarItem(2).Durability);
        if (Mark("StoneCheck12",18.85))
            UE_LOG(LogTemp,Display,TEXT("PACK12 stone after=%d wear=%d"),InventoryComponent->GetItemCount("Stone"),InventoryComponent->GetHotbarItem(2).Durability);
        if (Mark("Equip12",12))
        {
            InventoryComponent->AssignHotbarItem(0,"MetalPickaxe");
            InventoryComponent->SelectHotbarSlot(0);
        }
        if (Mark("Strike12",12.5)) PrimaryStrike();
        if (Mark("Swap12",13.6)) ToggleCamera();
        if (Mark("Use12",14)) PrimaryStrike();
        if (Mark("Glass12",15.1))
        {
            InventoryComponent->AddItem("Binoculars",TEXT("Binoculars"),1,1);
            InventoryComponent->AssignHotbarItem(1,"Binoculars");
            InventoryComponent->SelectHotbarSlot(1);
        }
        if (Mark("Push12",15.5)) PrimaryStrike();
        for (auto Shot : {TPair<FName,double>("Standing",1.6),TPair<FName,double>("Low",2.7),TPair<FName,double>("LowWalk12",3.7),
            TPair<FName,double>("Up12",5.2),TPair<FName,double>("Walk12",6.8),TPair<FName,double>("Run12",7.9),TPair<FName,double>("Sprint12",9.15),
            TPair<FName,double>("Collect12",11.07),TPair<FName,double>("Raise12",12.71),TPair<FName,double>("Hit12",12.93),
            TPair<FName,double>("First12",14.42),TPair<FName,double>("Hold12",13.95),TPair<FName,double>("Lens12",15.91),TPair<FName,double>("Grip12",17.6),TPair<FName,double>("Wind12",18.1),TPair<FName,double>("Rock12",18.33),TPair<FName,double>("Side12",19.52)})
        {
            if (!Mark(Shot.Key,Shot.Value)) continue;
            const auto* TestBody=GetMesh();
            auto* Anim=GetMesh()->GetSingleNodeInstance();
            UE_LOG(LogTemp,Display,TEXT("PACK12 %s %s %s meshZ=%.2f half=%.2f speed=%.0f floor=%.2f foot=%.2f"),*Shot.Key.ToString(),
                *GetNameSafe(TestBody->GetSkeletalMeshAsset()),*GetNameSafe(Anim?Anim->GetCurrentAsset():nullptr),
                TestBody->GetRelativeLocation().Z,GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),GetVelocity().Size2D(),Move->CurrentFloor.FloorDist,
                FMath::Min(TestBody->GetSocketLocation("foot_l").Z,TestBody->GetSocketLocation("foot_r").Z)-Move->CurrentFloor.HitResult.ImpactPoint.Z);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14")/(Shot.Key.ToString()+TEXT(".png"))),false,false);
        }
    }
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled() && InventoryComponent &&
        FParse::Param(FCommandLine::Get(),TEXT("ERArcPIE")) && GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))
    {
        const double Elapsed=GetWorld()->GetTimeSeconds()-3.;
        if (Elapsed>=0 && Elapsed<15)
        {
            const int32 Step=int32(Elapsed/1.5);
            const double T=Elapsed-Step*1.5;
            const int32 Case=Step%5;
            auto Once=[this,Step](const TCHAR* Stage)
            {
                FName Flag(*FString::Printf(TEXT("Arc%d%s"),Step,Stage));
                if (Tags.Contains(Flag)) return false;
                Tags.Add(Flag);
                return true;
            };
            if (Once(TEXT("Aim")))
            {
                if (Step==0)
                {
                    InventoryComponent->AddItem("MetalAxe",TEXT("Metal axe"),1,1);
                    InventoryComponent->AssignHotbarItem(1,"MetalAxe");
                    InventoryComponent->SelectHotbarSlot(1);
                }
                if (bFirstPerson!=(Step<5)) ToggleCamera();
                AERResourceNode* Tree=nullptr;
                for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                    if (It->NeedsAxe() && It->IsAvailable() && (!Tree || GetDistanceTo(*It)<GetDistanceTo(Tree))) Tree=*It;
                if (Tree)
                {
                    const FVector Base=Tree->GetActorLocation();
                    SetActorLocation(Base+FVector(Case==4?-370: -175,0,95),false,nullptr,ETeleportType::TeleportPhysics);
                    Controller->SetControlRotation(FRotator(-10,(Case==2 || Case==4)?0:23,0));
                    if (Case==3)
                    {
                        auto* Wall=GetWorld()->SpawnActor<AActor>();
                        auto* Box=NewObject<UBoxComponent>(Wall);
                        Wall->SetRootComponent(Box);
                        Box->SetBoxExtent(FVector(4,110,180));
                        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
                        Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                        Box->RegisterComponent();
                        Wall->SetActorLocation(Base+FVector(-85,0,110));
                        Wall->SetLifeSpan(1.3f);
                    }
                }
            }
            if (T>.35 && Once(TEXT("Click")))
            {
                const int32 Wood=InventoryComponent->GetItemCount("Wood");
                const int32 Wear=InventoryComponent->GetHotbarItem(1).Durability;
                StrikeTool(Case!=0);
                FTimerHandle Verify;
                GetWorldTimerManager().SetTimer(Verify,FTimerDelegate::CreateWeakLambda(this,[this,Wood,Wear,Case,Step]()
                {
                    const int32 Gain=InventoryComponent->GetItemCount("Wood")-Wood;
                    const int32 Loss=Wear-InventoryComponent->GetHotbarItem(1).Durability;
                    const bool Hit=Case==1 || Case==2;
                    UE_LOG(LogTemp,Display,TEXT("ARC11 step=%d wood=%d wear=%d pass=%d"),Step,Gain,Loss,int32(Gain==(Hit?15:0) && Loss==(Hit?2:0)));
                }),.65f,false);
            }
            if (T>.79 && Once(TEXT("Image")))
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Arc11")/FString::Printf(TEXT("Case%d.png"),Step)),false,false);
        }
    }
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled() && InventoryComponent && SurvivalComponent &&
        FParse::Param(FCommandLine::Get(),TEXT("ERStrikePIE")) && GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))
    {
        const double Age=GetWorld()->GetTimeSeconds()-3.;
        if (Age>=0 && Age<36*1.1)
        {
            static const FName Keys[]={"StoneAxe","MetalAxe","StonePickaxe","MetalPickaxe","Shovel","BuildingHammer","FishingRod","Flashlight","Binoculars"};
            const int32 Step=int32(Age/1.1);
            const int32 Slot=(Step/2)%9;
            const double T=Age-Step*1.1;
            const FName Id=Keys[Slot];
            const FString Label=FString::Printf(TEXT("%s_%s_%s"),*Id.ToString(),Step%2?TEXT("R"):TEXT("L"),Step<18?TEXT("FP"):TEXT("TP"));
            auto Once=[this,&Label](const FString& Suffix)
            {
                const FName Flag(*(Label+Suffix));
                if (Tags.Contains(Flag)) return false;
                Tags.Add(Flag);
                return true;
            };
            if (Once(TEXT("_select")))
            {
                if (bFirstPerson!=(Step<18)) ToggleCamera();
                if (Step<18 && Step%2==0)
                {
                    InventoryComponent->AddItem(Id,Id.ToString(),1,1);
                    InventoryComponent->AssignHotbarItem(Slot,Id);
                }
                InventoryComponent->SelectHotbarSlot(Slot);
            }
            if (T>.10 && Once(TEXT("_press")))
            {
                SurvivalComponent->Stamina=100;
                const FKey Button=Step%2?EKeys::RightMouseButton:EKeys::LeftMouseButton;
                for (const auto& Binding:InputComponent->KeyBindings)
                    if (Binding.Chord.Key==Button && Binding.KeyEvent==IE_Pressed) Binding.KeyDelegate.Execute(Button);
            }
            if (T>.53 && Once(TEXT("_verify")))
            {
                for (auto* Part:TInlineComponentArray<USkeletalMeshComponent*>(this))
                    if (auto* Node=Part->GetSingleNodeInstance())
                        if (Node->IsPlaying() && !Node->IsLooping())
                            UE_LOG(LogTemp,Display,TEXT("STRIKE10 %s active=%s clip=%s fov=%.0f"),*Label,*InventoryComponent->GetHotbarItemID(Slot).ToString(),*GetNameSafe(Node->GetCurrentAsset()),FirstPersonCamera->FieldOfView);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Break14")/(Label+TEXT(".png"))),false,false);
            }
        }
    }
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled() && InventoryComponent &&
        FParse::Param(FCommandLine::Get(),TEXT("ERAxePIE")) && GetWorld()->GetMapName().EndsWith(TEXT("ER_MainWorld")))
    {
        const double Age=GetWorld()->GetTimeSeconds();
        if (Age>=12 && Age<21 && FParse::Param(FCommandLine::Get(),TEXT("ERPosePIE")))
        {
            static const FName Keys[]={"StoneAxe","MetalAxe","StonePickaxe","MetalPickaxe","Shovel","BuildingHammer","FishingRod","Flashlight","Binoculars"};
            const int32 Slot=int32(Age-12);
            const FName Key=Keys[Slot];
            const FName Tag(*(Key.ToString()+TEXT("Grip")));
            if (!Tags.Contains(Tag))
            {
                Tags.Add(Tag);
                if (Slot==0) Controller->SetControlRotation(FRotator(0,100,0));
                if (Slot>=2) InventoryComponent->AddItem(Key,Key.ToString(),1,1);
                InventoryComponent->AssignHotbarItem(Slot,Key);
                InventoryComponent->SelectHotbarSlot(Slot);
            }
            const FName Shot(*(Tag.ToString()+TEXT("Shot")));
            if (Age>12.55+Slot && !Tags.Contains(Shot))
            {
                Tags.Add(Shot);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Pose09")/(Tag.ToString()+TEXT(".png"))),false,false);
            }
        }
        if (Age>9 && !Tags.Contains("AxeWoodStart"))
        {
            Tags.Add("AxeWoodStart");
            if (!bFirstPerson) ToggleCamera();
            AERResourceNode* Nearest=nullptr;
            for (TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                if (It->NeedsAxe() && It->IsAvailable() && (!Nearest || GetDistanceTo(*It)<GetDistanceTo(Nearest))) Nearest=*It;
            if (Nearest)
            {
                const FVector Base=Nearest->GetActorLocation();
                SetActorLocation(Base+FVector(-155,0,95),false,nullptr,ETeleportType::TeleportPhysics);
                Controller->SetControlRotation((Base+FVector(0,0,60)-FirstPersonCamera->GetComponentLocation()).Rotation());
                UE_LOG(LogTemp,Display,TEXT("AXE08 wood target %s"),*Nearest->GetName());
            }
        }
        if (Age>10 && !Tags.Contains("AxeWoodHit"))
        {
            Tags.Add("AxeWoodHit");
            UE_LOG(LogTemp,Display,TEXT("AXE08 wood before %d"),InventoryComponent->GetItemCount("Wood"));
            PrimaryStrike();
        }
        if (Age>11 && !Tags.Contains("AxeWoodEnd"))
        {
            Tags.Add("AxeWoodEnd");
            UE_LOG(LogTemp,Display,TEXT("AXE08 wood after %d durability %d"),InventoryComponent->GetItemCount("Wood"),InventoryComponent->GetHotbarItem(1).Durability);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Pose09/Wood.png")),false,false);
        }
        for (int32 Phase=0;Phase<2;++Phase)
        {
            const FName Key=Phase?TEXT("MetalAxe"):TEXT("StoneAxe");
            const double T=Age-4.-Phase*3.;
            if (T>=0 && !Tags.Contains(Key))
            {
                Tags.Add(Key);
                if (bFirstPerson!=(Phase==0)) ToggleCamera();
                InventoryComponent->AddItem(Key,Key.ToString(),1,1);
                InventoryComponent->AssignHotbarItem(Phase,Key);
                InventoryComponent->SelectHotbarSlot(Phase);
            }
            const FName SwingTag(*(Key.ToString()+TEXT("Swing")));
            if (T>.5 && !Tags.Contains(SwingTag))
            {
                Tags.Add(SwingTag);
                const float Before=SurvivalComponent->Stamina;
                for (const auto& Binding:InputComponent->KeyBindings)
                    if (Binding.Chord.Key==EKeys::LeftMouseButton && Binding.KeyEvent==IE_Pressed)
                    {
                        Binding.KeyDelegate.Execute(EKeys::LeftMouseButton);
                        Binding.KeyDelegate.Execute(EKeys::LeftMouseButton);
                    }
                UE_LOG(LogTemp,Display,TEXT("AXE08 %s stamina delta %.2f"),*Key.ToString(),Before-SurvivalComponent->Stamina);
            }
            const FName Shot(*(Key.ToString()+TEXT("Shot")));
            if (T>.88 && !Tags.Contains(Shot))
            {
                Tags.Add(Shot);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Pose09")/(Key.ToString()+TEXT(".png"))),false,false);
            }
        }
    }
    // Isolated input smoke test for the disposable editor template only.
    if (GetWorld()->WorldType==EWorldType::PIE && IsLocallyControlled()
        && FParse::Param(FCommandLine::Get(),TEXT("ERFitPIE"))
        && GetWorld()->GetMapName().EndsWith(TEXT("Template_Default")))
    {
        const double Age=GetWorld()->GetTimeSeconds();
        if (Age>=7.0 && Age<14.5 && InventoryComponent && FParse::Param(FCommandLine::Get(),TEXT("ERGripPIE")))
        {
            static const FName Tools[]={"StoneAxe","MetalAxe","StonePickaxe","MetalPickaxe","BuildingHammer","Shovel","FishingRod","Flashlight","Binoculars"};
            const int32 Slot=FMath::Clamp(int32((Age-7.)/.80),0,8);
            const FName Key=Tools[Slot];
            const FName TestTag(*(TEXT("ERGripTest_")+Key.ToString()));
            const FName ShotTag(*(TEXT("ERGripShot_")+Key.ToString()));
            if (!Tags.Contains(TestTag))
            {
                Tags.Add(TestTag);
                InventoryComponent->AddItem(Key,Key.ToString(),1,1);
                InventoryComponent->AssignHotbarItem(Slot,Key);
                InventoryComponent->SelectHotbarSlot(Slot);
            }
            if (Age>7.38+.80*Slot && !Tags.Contains(ShotTag))
            {
                Tags.Add(ShotTag);
                UE_LOG(LogTemp,Display,TEXT("GRIPCHECK %s slot=%d active=%s"),*Key.ToString(),Slot,*InventoryComponent->GetHotbarItemID(InventoryComponent->ActiveHotbarIndex).ToString());
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("H1SurvivorWork/FP06")/(Key.ToString()+TEXT(".png"))),false,false);
            }
        }
        if (Age>=14.5 && Age<20.0 && InventoryComponent && EquipmentView && FParse::Param(FCommandLine::Get(),TEXT("ERGripPIE")))
        {
            InventoryComponent->SelectHotbarSlot(0);
            if (Age>=15.1 && !Tags.Contains("FPAxeUse"))
            {
                Tags.Add("FPAxeUse");
                EquipmentView->PlayGather(true);
            }
            if (Age>16.5 && bFirstPerson) ToggleCamera();
            for (const auto& Shot : {TPair<FName,double>("AxeUse",15.49),TPair<FName,double>("AxeReady",16.3),TPair<FName,double>("AxeThird",17.25)})
            {
                if (Age<Shot.Value || Tags.Contains(Shot.Key)) continue;
                Tags.Add(Shot.Key);
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("H1SurvivorWork/FP06")/(Shot.Key.ToString()+TEXT(".png"))),false,false);
                TInlineComponentArray<USkeletalMeshComponent*> Pieces(this);
                for (auto* Part:Pieces)
                    if (auto* Node=Part->GetSingleNodeInstance())
                        UE_LOG(LogTemp,Display,TEXT("AXECHECK %s %s visible=%d"),*Shot.Key.ToString(),*GetNameSafe(Node->GetCurrentAsset()),Part->IsVisible());
            }
        }
        if (Age<7.0)
        {
            const bool WantFirst=Age<1.85 || Age>5.5;
            if (bFirstPerson!=WantFirst) ToggleCamera();
            auto Once=[this,Age](FName Label,double At)
            {
                if (Age<At || Tags.Contains(Label)) return false;
                Tags.Add(Label);
                return true;
            };
            if (Once("ERGatherTest",.92) && EquipmentView) EquipmentView->PlayGather(true);
            for (const auto& Shot : {TPair<FName,double>("Ready",.75),TPair<FName,double>("Reach",1.33),TPair<FName,double>("Run",3.42),TPair<FName,double>("Return",6.25)})
            {
                if (!Once(Shot.Key,Shot.Value)) continue;
                const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("H1SurvivorWork/FP06")/(Shot.Key.ToString()+TEXT(".png")));
                FScreenshotRequest::RequestScreenshot(Path,false,false);
                TInlineComponentArray<USkeletalMeshComponent*> Parts(this);
                for (auto* Part:Parts)
                    if (auto* Node=Part->GetSingleNodeInstance())
                        UE_LOG(LogTemp,Display,TEXT("ARMTEST %s %s %s visible=%d hiddenOwner=%d"),*Shot.Key.ToString(),
                            *GetNameSafe(Part->GetSkeletalMeshAsset()),*GetNameSafe(Node->GetCurrentAsset()),Part->IsVisible(),Part->bOwnerNoSee);
            }

            if (Age>=2.0 && Age<4.4)
            {
                Move->MaxWalkSpeed=Age<2.8 ? 140.f : Age<3.6 ? 450.f : 850.f;
                AddMovementInput(GetActorForwardVector(),1.f);
            }
            else Move->MaxWalkSpeed=WalkSpeed;
            if (auto* Instance=GetMesh()->GetSingleNodeInstance())
            {
                UE_LOG(LogTemp,Display,TEXT("FITPIE %.2f %s %s %.1f ground=%d third=%d"),
                    Age,*GetNameSafe(GetMesh()->GetSkeletalMeshAsset()),*GetNameSafe(Instance->GetCurrentAsset()),
                    GetVelocity().Size2D(),Move->IsMovingOnGround(),!bFirstPerson);
            }
        }
    }
#endif

    UpdateFoundation();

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
        EKeys::LeftMouseButton, IE_Pressed, this, &AERCharacter::PrimaryStrike);
    PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AERCharacter::AlternateStrike);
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
    PlayerInputComponent->BindKey(EKeys::U, IE_Pressed, this, &AERCharacter::BuildCabin);
    PlayerInputComponent->BindKey(EKeys::Y, IE_Pressed, this, &AERCharacter::GrowFood);
    PlayerInputComponent->BindKey(EKeys::H, IE_Pressed, this, &AERCharacter::ToggleFoundation);
    PlayerInputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AERCharacter::ConfirmFoundation);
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

namespace
{
    bool TraceInteraction(const UWorld& World,const FCollisionQueryParams& Params,
        FHitResult& Result,const FVector& From,const FVector& To)
    {
        if (!World.LineTraceSingleByChannel(Result,From,To,ECC_Visibility,Params)) return false;
        // A tree's simple hull can extend well beyond the trunk.
        auto* Resource=Cast<AERResourceNode>(Result.GetActor());
        if (!Resource || !Resource->NeedsAxe()) return true;
        FCollisionQueryParams Detailed=Params;
        Detailed.bTraceComplex=true;
        return World.LineTraceSingleByChannel(Result,From,To,ECC_Visibility,Detailed);
    }
}
AERResourceNode* AERCharacter::FindResource(FHitResult* Contact) const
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

    const auto ActiveFishingTool=InventoryComponent ? InventoryComponent->GetHotbarItemID(InventoryComponent->ActiveHotbarIndex) : NAME_None;
    const float CastRange=ActiveFishingTool=="FishingRod"?2400.f:ActiveFishingTool=="FishingNet"?1500.f:ActiveFishingTool=="FishingMagnet"?1800.f:0.f;
    const float TraceDistance =
        FMath::Max(float(InteractionDistance),CastRange) +
        (bFirstPerson ? 0.0f : 400.0f);

    const FVector End =
        Start + Forward * TraceDistance;

    FHitResult HitResult;
    FCollisionQueryParams QueryParams;

    QueryParams.AddIgnoredActor(this);
    const bool bHit=TraceInteraction(*GetWorld(),QueryParams,HitResult,Start,End);
    if (Contact) *Contact=HitResult;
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

    if (Distance > InteractionDistance && (Resource->ResourceType!=ERResourceType::Fish || Distance>CastRange))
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

void AERCharacter::PrimaryStrike() { StrikeTool(false); }
void AERCharacter::AlternateStrike() { StrikeTool(true); }

void AERCharacter::StrikeTool(bool Side)
{
    if (!HasAuthority() || !IsLocallyControlled() || IsInventoryOpen() || !InventoryComponent ||
        !SurvivalComponent || !SurvivalComponent->IsAlive() || GetWorld()->GetTimeSeconds()<NextStrikeTime) return;
    auto* Bag=InventoryComponent.Get();
    const auto Tool=Bag->GetHotbarItem(Bag->ActiveHotbarIndex);
    const bool Metal=Tool.ItemID=="MetalAxe" || Tool.ItemID=="MetalPickaxe";
    if (!FERInventoryItem::IsTool(Tool.ItemID)) return;
    const bool Light=Tool.ItemID=="Flashlight" || Tool.ItemID=="Binoculars" || Tool.ItemID=="FishingRod";
    const float Cost=Light?6.f:10.f;
    const float Damage=Light?5.f:Metal?35.f:20.f;
    if (Tool.Durability<=0 || SurvivalComponent->Stamina<Cost)
    {
        if (auto* PC=Cast<APlayerController>(GetController()))
            if (auto* HUD=Cast<AERHUD>(PC->GetHUD()))
                HUD->AddInteractionWarning(Tool.Durability<=0?TEXT("Repair tool"):TEXT("Low stamina"));
        return;
    }
    SurvivalComponent->Stamina-=Cost;
    NextStrikeTime=GetWorld()->GetTimeSeconds()+.88;
    if (EquipmentView) { EquipmentView->Sync(Bag,bFirstPerson); EquipmentView->PlayGather(bFirstPerson,Side); }
    FTimerHandle Impact;
    GetWorldTimerManager().SetTimer(Impact,FTimerDelegate::CreateWeakLambda(this,[this,Tool,Metal,Damage,Side]()
    {
        if (!IsLocallyControlled() || IsInventoryOpen() || !SurvivalComponent->IsAlive()) return;
        const auto Active=InventoryComponent->GetHotbarItem(InventoryComponent->ActiveHotbarIndex);
        if (Active.Instance!=Tool.Instance || Active.ItemID!=Tool.ItemID || Active.Durability<=0) return;
        auto* Camera=bFirstPerson?FirstPersonCamera.Get():ThirdPersonCamera.Get();
        const FVector Start=Camera->GetComponentLocation();
        const FVector Origin=GetPawnViewLocation();
        constexpr double Reach=240.;
        const FVector Forward=Camera->GetForwardVector();
        const FVector End=Start+Forward*(FVector::Distance(Start,Origin)+Reach);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(ERStrike),false,this);
        FHitResult Hit,Block;
        auto Trace=[&](FHitResult& Result,const FVector& From,const FVector& To)
        {
            return TraceInteraction(*GetWorld(),Params,Result,From,To);
        };
        // The reticle wins. Only a clear central miss opens the lateral arc.
        const bool Direct=Trace(Hit,Start,End)
            && FVector::DistSquared(Origin,Hit.ImpactPoint)<=Reach*Reach;
        if (Direct)
        {
            if (Trace(Block,Origin,Hit.ImpactPoint)
                && Block.GetActor()!=Hit.GetActor()) return;
        }
        else
        {
            if (!Side) return;
            const FVector Up=Camera->GetUpVector();
            bool Found=false;
            for (float Angle : {5.f,-5.f,10.f,-10.f,15.f,-15.f,20.f,-20.f,25.f,-25.f,30.f,-30.f})
            {
                const FVector Tip=Origin+Forward.RotateAngleAxis(Angle,Up)*Reach;
                if (!Trace(Hit,Origin,Tip)) continue;
                if (!Cast<AERResourceNode>(Hit.GetActor()) && !Cast<AERCreature>(Hit.GetActor()) && !(Hit.GetActor() && Hit.GetActor()->ActorHasTag("Game58"))) continue;
                if (Trace(Block,Start,Hit.ImpactPoint)
                    && Block.GetActor()!=Hit.GetActor()) continue;
                Found=true;
                break;
            }
            if (!Found) return;
        }
        if(auto* Animal=Hit.GetActor(); Animal && Animal->ActorHasTag("Game58"))
        {
            if(Animal->ActorHasTag("Dead58") || (Tool.ItemID!="StoneAxe" && Tool.ItemID!="MetalAxe")) return;
            if(!InventoryComponent->WearTool(Tool.ItemID,Metal?2:5)) return;
            const int32 Required=Animal->GetComponentsBoundingBox(true).GetSize().Z>180 ? 6 : 2;
            Animal->Tags.Add("Hit58");
            if(Metal) Animal->Tags.Add("Hit58");
            const int32 Hits=Animal->Tags.FilterByPredicate([](FName N){return N=="Hit58";}).Num();
            if(Hits<Required)
            {
                if(GEngine) GEngine->AddOnScreenDebugMessage(580,2,FColor::Yellow,FString::Printf(TEXT("Hunt   %d / %d"),Hits,Required));
                return;
            }
            Animal->Tags.Add("Dead58");
            Animal->SetActorEnableCollision(false);
            Animal->SetActorHiddenInGame(true);
            const int32 Meat=InventoryComponent->AddItem("RawMeat",TEXT("Raw Meat"),Required,50);
            if(GEngine) GEngine->AddOnScreenDebugMessage(580,4,FColor::White,FString::Printf(TEXT("Raw meat +%d / %d  |  Cook at campfire"),Meat,Required));
            FTimerHandle Respawn;
            GetWorldTimerManager().SetTimer(Respawn,FTimerDelegate::CreateWeakLambda(Animal,[Animal](){
                Animal->Tags.Remove("Dead58");
                Animal->Tags.Remove("Hit58");
                Animal->SetActorHiddenInGame(false);
                Animal->SetActorEnableCollision(true);
            }),300.f,false);
            return;
        }
        if (auto* Node=Cast<AERResourceNode>(Hit.GetActor()))
        {
            if (!Node->IsLoose() && Node->IsAvailable() && Tool.ItemID!="FishingRod" && UERInventoryComponent::MatchesResource(Tool.ItemID,Node->GetResourceID())) GatherNode(Node,false,&Hit);
        }
        else if (auto* Target=Cast<AERCreature>(Hit.GetActor()))
        {
            if (!Target->IsAlive() || !Target->IsPredatory() || Target->Needs.Trust>=50 ||
                !InventoryComponent->WearTool(Tool.ItemID,Metal?2:5)) return;
            Target->Health=FMath::Max(0.f,Target->Health-Damage);
            if (!Target->IsAlive()) Target->GetCharacterMovement()->DisableMovement();
        }
    }),.39f,false);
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
    FHitResult Contact;
    AERResourceNode* Resource=FindResource(&Contact);

    if (!IsValid(Resource))
    {
        return;
    }

    if (Resource->ResourceType==ERResourceType::Fish)
    {
        const auto Rod=InventoryComponent->GetHotbarItem(InventoryComponent->ActiveHotbarIndex);
        if ((Rod.ItemID!="FishingRod" && Rod.ItemID!="FishingNet" && Rod.ItemID!="FishingMagnet") || Rod.Durability<=0)
        {
            if (auto* PC=Cast<APlayerController>(GetController()))
                if (auto* HUD=Cast<AERHUD>(PC->GetHUD())) HUD->AddInteractionWarning(TEXT("EQUIP ROD, NET OR MAGNET"));
            return;
        }
        if (GetWorld()->GetTimeSeconds()<NextStrikeTime) return;
        const double Now=GetWorld()->GetTimeSeconds();
        if(Rod.ItemID=="FishingMagnet")
        {
            auto* PC=Cast<APlayerController>(GetController());
            auto* H=PC?Cast<AERHUD>(PC->GetHUD()):nullptr;
            if(Now<Resource->NextSalvageTime)
            {
                if(H) H->AddInteractionWarning(TEXT("NO METAL HERE YET"));
                return;
            }
            if(!InventoryComponent->Harvest("Salvage",TEXT("Iron"),1,1,50))
            {
                if(H) H->AddInteractionWarning(TEXT("CHECK WEIGHT AND INVENTORY SPACE"));
                return;
            }
            Resource->NextSalvageTime=Now+120.;
            NextStrikeTime=Now+5.;
            if(H) H->AddGatherNotification("Iron",TEXT("Iron"),1);
            if(HasAuthority()) Progression.Award(1);
            return;
        }
        if(Rod.ItemID=="FishingNet")
        {
            const int32 Before=InventoryComponent->GetItemCount("Fish");
            const FVector Center=Resource->GetActorLocation();
            GatherNode(Resource,false,nullptr);
            if(Before==InventoryComponent->GetItemCount("Fish")) return;
            NextStrikeTime=Now+7.;
            AERResourceNode* Second=nullptr;
            double Best=650.;
            for(TActorIterator<AERResourceNode> It(GetWorld());It;++It)
            {
                if(*It==Resource || It->ResourceType!=ERResourceType::Fish || !It->IsAvailable() || GetDistanceTo(*It)>1500) continue;
                const double D=FVector::Dist(Center,It->GetActorLocation());
                if(D<Best) {Best=D;Second=*It;}
            }
            if(Second && InventoryComponent->GetHotbarItemID(InventoryComponent->ActiveHotbarIndex)=="FishingNet")
                GatherNode(Second,false,nullptr);
            return;
        }
        NextStrikeTime=Now+2.5;
        GatherNode(Resource,true,nullptr);
        return;
    }
    if (Resource->NeedsAxe() || Resource->NeedsPickaxe())
    {
        const auto Tool=InventoryComponent->GetHotbarItem(InventoryComponent->ActiveHotbarIndex);
        if (Tool.Durability>0 && UERInventoryComponent::MatchesResource(Tool.ItemID,Resource->GetResourceID())) PrimaryStrike();
        else if (auto* PC=Cast<APlayerController>(GetController()))
            if (auto* HUD=Cast<AERHUD>(PC->GetHUD())) HUD->AddInteractionWarning(Resource->NeedsPickaxe()?TEXT("EQUIP A PICKAXE"):TEXT("EQUIP AN AXE"));
        return;
    }
    GatherNode(Resource,true,&Contact);
}

void AERCharacter::GatherNode(AERResourceNode* Resource,bool Animate,const FHitResult* Contact)
{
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
    if (bSuccess && AddedAmount>0 && !Resource->IsLoose() && Contact && Contact->bBlockingHit && Contact->GetActor()==Resource)
        HarvestBurst(ItemID,*Contact);
    if (Animate && EquipmentView && bSuccess && AddedAmount>0)
    {
        const FName Tool=InventoryComponent->GetHotbarItemID(InventoryComponent->ActiveHotbarIndex);
        if (Resource->IsLoose() || !FERInventoryItem::IsTool(Tool)) EquipmentView->PlayPickup(bFirstPerson);
        else EquipmentView->PlayGather(bFirstPerson);
    }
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
                    InventoryComponent->WeightGrams()+FERInventoryItem::Grams(ItemID)>InventoryComponent->CapacityGrams()
                        ? TEXT("CARRY WEIGHT LIMIT - DROP ITEMS OR EQUIP A PACK") : TEXT("NO FREE INVENTORY SLOT")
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





