#include "ImageUtils.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BrushComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "Model.h"
#include "ERInventorySlotWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "UObject/UObjectIterator.h"
#include "EREquipmentView.h"
#include "ERCraftingComponent.h"
#include "ERInventoryWidget.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "ERCharacter.h"
#include "ERWorldGenerator.h"
#include "Components/CapsuleComponent.h"
#include "ERInventoryComponent.h"
#include "ERSurvivalComponent.h"
#include "Components/SpotLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

void AERCharacter::PickupStack()
{
    if (IsInventoryOpen() || !InventoryComponent || !SurvivalComponent || !SurvivalComponent->IsAlive()
        || GetWorld()->GetTimeSeconds()<NextStrikeTime) return;
    const int32 Slot=InventoryComponent->NearbyIndex();
    if (!InventoryComponent->Ground.IsValidIndex(Slot)) return;
    const FERGroundStack Pending=InventoryComponent->Ground[Slot];
    NextStrikeTime=GetWorld()->GetTimeSeconds()+.9;
    if (EquipmentView) EquipmentView->PlayPickup(bFirstPerson);
    FTimerHandle Contact;
    GetWorldTimerManager().SetTimer(Contact,FTimerDelegate::CreateWeakLambda(this,[this,Pending]()
    {
        if (IsInventoryOpen() || !SurvivalComponent->IsAlive()) return;
        const int32 Nearby=InventoryComponent->NearbyIndex();
        if (!InventoryComponent->Ground.IsValidIndex(Nearby)) return;
        const auto& Stack=InventoryComponent->Ground[Nearby];
        if (Stack.Item.Instance==Pending.Item.Instance && Stack.Item.ItemID==Pending.Item.ItemID &&
            Stack.Location.Equals(Pending.Location,1.f)) InventoryComponent->PickUpNearby();
    }),.5f,false);
}

void AERCharacter::UpdateFieldEquipment(float Delta)
{
    if (!IsLocallyControlled() || !InventoryComponent || !SurvivalComponent) return;
    auto* Bag=InventoryComponent.Get();
    const int32 Index=Bag->ActiveHotbarIndex;
    const FName Id=Bag->GetHotbarItemID(Index);
    const bool Available=!IsInventoryOpen() && SurvivalComponent->IsAlive();
    const bool Optical=Available && (Id==TEXT("Binoculars") || Id==TEXT("Flashlight"));
    const bool Using=Optical && Bag->GetHotbarItem(Index).Durability>0;
    const bool Lamp=Using && Id==TEXT("Flashlight");
    const bool Zoom=Using && GetWorld()->GetTimeSeconds()>=NextStrikeTime && Id==TEXT("Binoculars");
    if (Lamp && !FieldLamp)
    {
        FieldLamp=NewObject<USpotLightComponent>(this);
        FieldLamp->SetupAttachment(FirstPersonCamera);
        FieldLamp->SetMobility(EComponentMobility::Movable);
        FieldLamp->SetIntensity(6000.f);
        FieldLamp->SetAttenuationRadius(2300.f);
        FieldLamp->SetInnerConeAngle(12.f);
        FieldLamp->SetOuterConeAngle(27.f);
        FieldLamp->SetCastShadows(false);
        FieldLamp->RegisterComponent();
    }
    if (FieldLamp && FieldLamp->IsVisible()!=Lamp) FieldLamp->SetVisibility(Lamp);
    if (Lamp) FieldLamp->SetWorldRotation(GetControlRotation());
    if (Zoom!=bOpticsActive)
    {
        bOpticsActive=Zoom;
        FirstPersonCamera->SetFieldOfView(Zoom?32.f:90.f);
        ThirdPersonCamera->SetFieldOfView(Zoom?32.f:90.f);
    }
    if (Using)
    {
        float& Time=Lamp?LightTime:ZoomTime;
        Time+=Delta;
        if (Time>=10.f){ Time-=10.f; Bag->WearTool(Id,1); }
    }
    PickupHintDelay-=Delta;
    if (PickupHintDelay<=0.f)
    {
        PickupHintDelay=.25f;
        const int32 Nearby=Available ? Bag->NearbyIndex():INDEX_NONE;
        if (GEngine && Nearby!=INDEX_NONE)
        {
            const auto& V=Bag->Ground[Nearby].Item;
            GEngine->AddOnScreenDebugMessage(91025,.3f,FColor::White,
                FString::Printf(TEXT("Nearby: %s x%d   [T] Pick up"),*V.ItemName,V.Quantity));
        }
    }
}

void AERCharacter::CheckFieldEquipment()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("ERV2Travel")) && GetWorld()->WorldType==EWorldType::PIE)
    {
        const FVector Samples[]={{2050,3000,16162.5},{3900,1530,92243.75},{6350,1950,68246.875},{4910,3850,2515.625},{6220,3720,17471.875},{2400,5280,8281.25},{4770,6280,2321.875}};
        GetCharacterMovement()->DisableMovement();
        const auto* Gen=GetDefault<AERWorldGenerator>();
        for(int32 I=0;I<7;I++){
            const FVector S=Samples[I];
            const FVector Point((S.X-4064)*1600000./8128.,(S.Y-4064)*1600000./8128.,S.Z);
            const int32 Zone=int32(Gen->GetBiome(S.X/8128.,S.Y/8128.));
            FTimerHandle MoveTimer,CheckTimer;
            GetWorldTimerManager().SetTimer(MoveTimer,FTimerDelegate::CreateWeakLambda(this,[this,Point,I](){
                AActor* Anchor=GetWorld()->SpawnActor<AActor>();
                if (!Anchor) return;
                Anchor->SetFlags(RF_Transient);
                auto* Root=NewObject<USceneComponent>(Anchor);
                Anchor->SetRootComponent(Root);
                Root->RegisterComponent();
                Anchor->SetActorLocation(Point);
                auto* Stream=NewObject<UWorldPartitionStreamingSourceComponent>(Anchor);
                Stream->TargetState=EStreamingSourceTargetState::Loaded;
                Stream->EnableStreamingSource();
                Stream->RegisterComponent();
                Anchor->SetLifeSpan(4.f);
                const double Start=GetWorld()->GetTimeSeconds();
                auto Timer=MakeShared<FTimerHandle>();
                GetWorldTimerManager().SetTimer(*Timer,FTimerDelegate::CreateWeakLambda(this,[this,Point,I,Timer,Start,Weak=TWeakObjectPtr<UWorldPartitionStreamingSourceComponent>(Stream)](){
                    const double Wait=GetWorld()->GetTimeSeconds()-Start;
                    const bool Ready=Weak.IsValid() && Weak->IsStreamingCompleted();
                    if (Ready && Weak->TargetState==EStreamingSourceTargetState::Loaded && Wait<3.25)
                    {
                        Weak->TargetState=EStreamingSourceTargetState::Activated;
                        return;
                    }
                    if (!Ready && Wait<3.5) return;
                    GetWorldTimerManager().ClearTimer(*Timer);
                    UE_LOG(LogTemp,Display,TEXT("PRELOAD %d ready %d seconds %.3f"),I,int(Ready),Wait);
                    if (Ready) { SetActorLocation(Point+FVector(0,0,500),false,nullptr,ETeleportType::TeleportPhysics); if (GetController() && FParse::Param(FCommandLine::Get(),TEXT("ERRegionShots"))) { constexpr float Headings[]={155,315,239,86,135,24,225}; GetController()->SetControlRotation(FRotator(-16,Headings[I],0)); } }
                }),.05f,true,.15f);
            }),.2f+I*5.f,false);
            GetWorldTimerManager().SetTimer(CheckTimer,FTimerDelegate::CreateWeakLambda(this,[this,Point,I,Zone](){
                FHitResult Hit;
                const bool Floor=GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,250),Point-FVector(0,0,300),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(RegionCheck),false,this));
                UE_LOG(LogTemp,Display,TEXT("REGION %d biome %d hit %d error_cm %.3f surface %s"),I,Zone,int(Floor),Hit.ImpactPoint.Z-Point.Z,*GetNameSafe(Hit.GetActor()));
                for(int32 J=0;J<5;++J){
                    const FVector Test=Point+FVector(J==1?33:J==2?-33:0,J==3?33:J==4?-33:0,0);
                    FHitResult H;
                    const bool HitGround=GetWorld()->LineTraceSingleByChannel(H,Test+FVector(0,0,150000),Test-FVector(0,0,230000),ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(RegionWide),false,this));
                    UE_LOG(LogTemp,Display,TEXT("WIDE %d %d %d delta %.2f player %.2f actor %s"),I,J,int(HitGround),H.ImpactPoint.Z-Test.Z,FVector::Dist(GetActorLocation(),Point),*GetNameSafe(H.GetActor()));
                }
                for(int32 Shape=0;Shape<2;++Shape)
                {
                    FHitResult H;
                    const FCollisionShape Body=Shape?GetCapsuleComponent()->GetCollisionShape():FCollisionShape::MakeSphere(1.f);
                    const bool HitGround=GetWorld()->SweepSingleByChannel(H,Point+FVector(0,0,350),Point-FVector(0,0,350),FQuat::Identity,Shape?ECC_Pawn:ECC_Visibility,Body,FCollisionQueryParams(SCENE_QUERY_STAT(RegionBody),false,this));
                    UE_LOG(LogTemp,Display,TEXT("BODYCHECK %d shape %d hit %d delta %.2f normal %.3f"),I,Shape,int(HitGround),H.ImpactPoint.Z-Point.Z,H.ImpactNormal.Z);
                }
                if(FParse::Param(FCommandLine::Get(),TEXT("ERRegionShots")) || I==1 || I==6) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Terrain7/Region%d.png"),I),true,false);
            }),4.2f+I*5.f,false);
        }
        return;
    }
    FString StationSlot;
    if (FParse::Param(FCommandLine::Get(),TEXT("ERStations")) && FParse::Value(FCommandLine::Get(),TEXT("ERChestRun="),StationSlot) && GetWorld()->WorldType==EWorldType::PIE)
    {
        auto* Bag=InventoryComponent.Get();
        UE_LOG(LogTemp,Display,TEXT("STATIONS start %s grounded %d"),*GetActorLocation().ToString(),int(GetCharacterMovement()->IsMovingOnGround()));
        OpenInventory();
        CloseInventory();
        auto* Craft=FindComponentByClass<UERCraftingComponent>();
        const double Yaw=GetControlRotation().Yaw;
        auto Later=[this](float T,auto F){
            FTimerHandle H;
            GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,F),T,false);
        };
        auto Place=[this,Bag](FName Id,int32 Index,double Angle)
        {
            GetController()->SetControlRotation(FRotator(-26,Angle,0));
            if (!Bag->AddItem(Id,Id.ToString(),1,1) || !Bag->AssignHotbarItem(Index,Id)) return;
            Bag->SelectHotbarSlot(Index);
            DeployStation();
            UE_LOG(LogTemp,Display,TEXT("STATIONS %s placed %d locked %d"),*Id.ToString(),int(Bag->StationLocked(Id)),int(!Bag->RemoveItem(Id,1)));
        };
        if (FParse::Param(FCommandLine::Get(),TEXT("ERStationRead")))
        {
            bool Restored=TransferPlayer(false) && Bag->Deployed.Num()==4;
            for (const FName Id : TArray<FName>{"CookStation","Campfire","Workbench","RepairStation"})
                Restored=Restored && Bag->StationLocked(Id) && Bag->GetItemCount(Id)==1 && Bag->StationAvailable(Id);
            UE_LOG(LogTemp,Display,TEXT("STATIONS restart %d"),int(Restored));
            return;
        }
        Place("Campfire",7,Yaw);
        Later(3.f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("FirePit.png"),true,false); });
        Later(4.f,[Place,Yaw](){ Place("CookStation",8,Yaw+85); });
        Later(7.f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("CookStation.png"),true,false); });
        Later(8.f,[Place,Yaw](){ Place("Workbench",6,Yaw+180); });
        Later(11.f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("BenchV2.png"),true,false); });
        Later(12.f,[Place,Yaw](){ Place("RepairStation",5,Yaw+270); });
        Later(15.f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RepairV2.png"),true,false); });
        Later(16.f,[this,Bag,Craft](){
            if (Bag->Deployed.Num()!=4 || !TransferPlayer(true)) return;
            if (!Craft) { UE_LOG(LogTemp,Error,TEXT("STATIONS no crafting component"));return; }
            TMap<FName,FTransform> Old;
            for (auto& Pair:Bag->Deployed) if (Pair.Value.IsValid()) Old.Add(Pair.Key,Pair.Value->GetActorTransform());
            Bag->PackStations();
            bool Ok=TransferPlayer(false) && Bag->Deployed.Num()==4 && Old.Num()==4;
            for (auto& Pair:Old)
            {
                auto* A=Bag->Deployed.FindRef(Pair.Key).Get();
                Ok=Ok && A && A->GetActorTransform().Equals(Pair.Value,0.01);
            }
            Bag->AddItem("Fish",TEXT("Fish"),1);
            UE_LOG(LogTemp,Display,TEXT("STATIONS restored %d berries %d fish %d"),int(Ok),int(Craft->CanCraft("RoastedBerries",Bag)),int(Craft->CanCraft("CookedFish",Bag)));
        });
        Later(17.f,[Bag,Craft](){
            const bool Berries=Craft && Craft->CraftItem("RoastedBerries",Bag) && Bag->HasItem("RoastedBerries");
            const bool Fish=Craft && Craft->CraftItem("CookedFish",Bag) && Bag->HasItem("CookedFish");
            UE_LOG(LogTemp,Display,TEXT("STATIONS crafted berries %d fish %d"),int(Berries),int(Fish));
        });
        Later(18.f,[this,Bag](){
            const FVector Origin=GetActorLocation();
            const float Heat=Bag->CampfireWarmth();
            const bool Near=Bag->RepairCost()==1 && Bag->StationAvailable("Workbench");
            SetActorLocation(Origin+FVector(1000,0,0),false,nullptr,ETeleportType::TeleportPhysics);
            UE_LOG(LogTemp,Display,TEXT("STATIONS warmth near %.2f far %.2f"),Heat,Bag->CampfireWarmth());
            const bool Far=Bag->RepairCost()==2 && !Bag->StationAvailable("Workbench");
            SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);
            UE_LOG(LogTemp,Display,TEXT("STATIONS near %d far %d"),int(Near),int(Far));
        });
        Later(20.f,[this,Bag](){
            for (int32 Index:{8,7,6,5}) { Bag->SelectHotbarSlot(Index); DeployStation(); }
            UE_LOG(LogTemp,Display,TEXT("STATIONS packed %d"),int(Bag->Deployed.IsEmpty() && Bag->GetItemCount("Campfire")==1 && Bag->GetItemCount("CookStation")==1 && Bag->GetItemCount("Workbench")==1 && Bag->GetItemCount("RepairStation")==1));
        });
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("ERWaterPIE")) && GetWorld()->WorldType==EWorldType::PIE)
    {
        const FVector Origin=GetActorLocation();
        FActorSpawnParameters Args;
        Args.ObjectFlags|=RF_Transient;
        Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Pool=GetWorld()->SpawnActor<APhysicsVolume>(APhysicsVolume::StaticClass(),Origin+FVector(0,0,500),FRotator::ZeroRotator,Args);
        if (!Pool) return;
        Pool->bWaterVolume=true;
        Pool->Priority=150;
        Pool->FluidFriction=.3f;
        auto* Brush=Pool->GetBrushComponent();
        Brush->UnregisterComponent();
        Brush->Brush=NewObject<UModel>(Pool);
        Brush->Brush->Bounds=FBoxSphereBounds(FBox(FVector(-1500,-1500,-400),FVector(1500,1500,400)));
        Brush->BrushBodySetup=NewObject<UBodySetup>(Brush);
        Brush->BrushBodySetup->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        Brush->BrushBodySetup->AggGeom.BoxElems.Add(FKBoxElem(3000.f,3000.f,800.f));
        Brush->SetCollisionProfileName(TEXT("PhysicsVolume"));
        Brush->SetGenerateOverlapEvents(true);
        Brush->RegisterComponent();
        Pool->SetActorEnableCollision(true);
        auto* Bag=InventoryComponent.Get();
        auto* S=SurvivalComponent.Get();
        auto* Move=GetCharacterMovement();
        auto* PC=CastChecked<APlayerController>(GetController());
        auto Later=[this](float Time,auto RunStep){
            FTimerHandle H;
            GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,RunStep),Time,false);
        };
        auto Key=[PC](FKey K,bool Press){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Press?IE_Pressed:IE_Released,Press?1.f:0.f,false,0));
        };
        auto Log=[this,S,Move,Pool,Origin](const TCHAR* Name){
            UE_LOG(LogTemp,Display,TEXT("AQUA %s volume=%d inside=%d swim=%d wet=%d z=%.1f air=%.3f hp=%.2f"),Name,
                int(GetPhysicsVolume()==Pool),int(Pool->EncompassesPoint(GetPawnViewLocation())),int(Move->IsSwimming()),
                int(S->bUnderwater),GetActorLocation().Z-Origin.Z,S->AirSeconds,S->Health);
        };
        Log(TEXT("dry"));
        SetActorLocation(Origin+FVector(0,0,785),false,nullptr,ETeleportType::TeleportPhysics);
        Later(.5f,[=](){ Log(TEXT("entered")); Key(EKeys::LeftControl,true); });
        Later(1.7f,[=](){ Key(EKeys::LeftControl,false); Log(TEXT("dive")); });
        Later(2.f,[=](){
            Log(TEXT("bare"));
            bool Ok=Bag->AddItem(TEXT("DiveMask"),TEXT("Dive Mask"),1)==1 && Bag->ToggleGear(TEXT("DiveMask"));
            Ok=Ok && Bag->AddItem(TEXT("DiveTank"),TEXT("Tank"),1)==1 && Bag->ToggleGear(TEXT("DiveTank"));
            UE_LOG(LogTemp,Display,TEXT("AQUA gear %d"),int(Ok));
        });
        Later(3.f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Diving.png"),true,false); });
        Later(3.35f,[this](){OpenInventory();});
        Later(4.f,[=](){Log(TEXT("equipped")); S->AirSeconds=.1f;});
        Later(4.15f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("AirMenu.png"),true,false); });
        Later(4.65f,[this](){CloseInventory();});
        Later(4.88f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Oxygen.png"),true,false); });
        Later(5.f,[=](){Log(TEXT("exhausted")); Key(EKeys::SpaceBar,true);});
        Later(8.7f,[=](){Log(TEXT("rise")); Key(EKeys::SpaceBar,false);});
        Later(9.2f,[=](){Log(TEXT("surface"));});
        Later(13.5f,[=](){Log(TEXT("float"));});
        Later(14.f,[this,Origin](){SetActorLocation(Origin,false,nullptr,ETeleportType::TeleportPhysics);});
        Later(16.f,[=](){Log(TEXT("land"));});
        return;
    }

    FString Run;
    if (FParse::Value(FCommandLine::Get(),TEXT("ERChestRun="),Run))
    {
        FGuid TestGuid;
        if (!FGuid::Parse(Run,TestGuid) || GetWorld()->WorldType!=EWorldType::PIE) return;
        auto* Bag=InventoryComponent.Get();
        const bool Loading=FParse::Param(FCommandLine::Get(),TEXT("ERChestRead"));
        auto Check=[](bool Ok,const TCHAR* Label){
            UE_LOG(LogTemp,Display,TEXT("RESTART %s %d"),Label,int(Ok)); return Ok;
        };
        auto Later=[this](float Time,auto RunStep){
            FTimerHandle H;
            GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,RunStep),Time,false);
        };
        auto Click=[this,Bag](FName Item,FString Label){
            const bool Deposit=!Item.IsNone();
            UWidget* W=nullptr;
            if (Deposit)
            {
                const int32 Slot=Bag->InventorySlots.IndexOfByPredicate([Item](const FERInventoryItem& V){return V.ItemID==Item;});
                for (TObjectIterator<UERInventorySlotWidget> It;It;++It)
                    if (It->GetWorld()==GetWorld() && !It->IsHotbarSlot() && It->GetSlotIndex()==Slot && It->GetCachedWidget().IsValid() && It->GetCachedGeometry().GetLocalSize().X>1)
                    { W=*It; break; }
            }
            else
            {
                for (TObjectIterator<UButton> It;It;++It)
                {
                    if (It->GetWorld()!=GetWorld() || !It->GetCachedWidget().IsValid()) continue;
                    auto* Text=Cast<UTextBlock>(It->GetContent());
                    if (Text && Text->GetText().ToString()==Label && It->GetCachedGeometry().GetLocalSize().X>1) { W=*It; break; }
                }
            }
            if (!W) { UE_LOG(LogTemp,Display,TEXT("RESTART widget missing %s"),*Label); return false; }
            const auto Geo=W->GetCachedGeometry();
            const FVector2D P=Geo.LocalToAbsolute(Geo.GetLocalSize()*.5f);
            auto& Slate=FSlateApplication::Get();
            auto Path=Slate.LocateWindowUnderMouse(P,Slate.GetInteractiveTopLevelWindows(),false,0);
            if (!Path.IsValid()) return false;
            const FKey Key=Deposit?EKeys::RightMouseButton:EKeys::LeftMouseButton;
            const FModifierKeysState Mods(false,false,Deposit,false,false,false,false,false,false);
            TSet<FKey> Held;
            FPointerEvent Motion(0,P,P-FVector2D(10,0),Held,EKeys::Invalid,0.f,Mods);
            Slate.RoutePointerMoveEvent(Path,Motion,false);
            UE_LOG(LogTemp,Display,TEXT("RESTART %s at %s hit %s"),*Label,*P.ToString(),*Path.GetLastWidget()->GetTypeAsString());
            Held.Add(Key);
            FPointerEvent Down(0,P,P,Held,Key,0.f,Mods);
            const bool Handled=Slate.RoutePointerDownEvent(Path,Down).IsEventHandled();
            Held.Reset();
            FPointerEvent Up(0,P,P,Held,Key,0.f,Mods);
            const bool Released=Slate.RoutePointerUpEvent(Path,Up).IsEventHandled();
            UE_LOG(LogTemp,Display,TEXT("RESTART down %d up %d"),int(Handled),int(Released));
            return Handled;
        };
        const FString Proof=FPaths::ProjectSavedDir()/("Proof"+Run+".txt");
        if (!Loading)
        {
            FName Kit(TEXT("StorageChest"));
            if (!Check(Bag->AddItem(Kit,TEXT("Storage Chest"),1,1)==1 && Bag->AssignHotbarItem(8,Kit),TEXT("kit"))) return;
            Bag->SelectHotbarSlot(8);
            DeployStation();
        }
        else if (!Check(TransferPlayer(false),TEXT("read"))) return;
        if (!Check(Bag->Chests.Num()==1 && Bag->Chests[0].Actor.IsValid(),TEXT("actor"))) return;
        const auto& C=Bag->Chests[0];
        const FString Fingerprint=C.Id.ToString()+C.Actor->GetActorLocation().ToString()+C.Actor->GetActorRotation().ToString();
        if (Loading)
        {
            FString Expected;
            if (!Check(FFileHelper::LoadFileToString(Expected,*Proof) && Fingerprint==Expected && C.Items.Num()==2 &&
                C.Items[0].ItemID==TEXT("Wood") && C.Items[1].ItemID==TEXT("Stone"),TEXT("match"))) return;
        }
        Later(.5f,[this,Bag,Check](){
            GetController()->SetControlRotation((Bag->Chests[0].Location-GetPawnViewLocation()).Rotation());
            Interact();
            Check(IsInventoryOpen() && Bag->OpenChest==0,TEXT("open"));
        });
        if (!Loading)
        {
            Later(1.f,[=](){Check(Click(TEXT("Wood"),TEXT("")) && Bag->Chests[0].Items.Num()==1,TEXT("mouseWood"));});
            Later(2.f,[=](){Check(Click(TEXT("Stone"),TEXT("")) && Bag->Chests[0].Items.Num()==2,TEXT("mouseStone"));});
            Later(3.f,[this,Bag,Check,Proof,Fingerprint](){
                CloseInventory();
                Check(Bag->Chests[0].Items.Num()==2 && TransferPlayer(true) && FFileHelper::SaveStringToFile(Fingerprint,*Proof),TEXT("write"));
            });
        }
        else
        {
            Later(1.f,[=](){Check(Click(NAME_None,TEXT("Next")) && Bag->StorageIndex==0,TEXT("next"));});
            Later(1.5f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ChestNext.png"),true,false); });
            Later(2.f,[=](){Check(Click(NAME_None,TEXT("Withdraw")) && Bag->HasItem(TEXT("Wood")) && Bag->Chests[0].Items.Num()==1 && Bag->Chests[0].Items[0].ItemID==TEXT("Stone"),TEXT("withdraw"));});
            Later(2.5f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ChestAfter.png"),true,false); });
        }
        return;
    }

    if (FParse::Param(FCommandLine::Get(),TEXT("ERChestProbe")) && FParse::Param(FCommandLine::Get(),TEXT("ERCheckSave")))
    {
        auto* Bag=InventoryComponent.Get();
        const FName Kit(TEXT("StorageChest"));
        auto Face=[this,Bag](int32 N){
            GetController()->SetControlRotation((Bag->Chests[N].Location-GetPawnViewLocation()).Rotation());
        };
        auto Check=[](bool Ok,const TCHAR* Label){
            UE_LOG(LogTemp,Display,TEXT("CHEST %s %d"),Label,int(Ok)); return Ok;
        };
        const double Yaw=GetControlRotation().Yaw;
        for (int32 N=0;N<2;++N)
        {
            GetController()->SetControlRotation(FRotator(-25,Yaw+N*75,0));
            if (!Check(Bag->AddItem(Kit,TEXT("Storage Chest"),1,1)==1 && Bag->AssignHotbarItem(8,Kit),TEXT("kit"))) return;
            Bag->SelectHotbarSlot(8);
            DeployStation();
            if (!Check(Bag->Chests.Num()==N+1 && !Bag->HasItem(Kit),TEXT("placed"))) return;
            Face(N);
            Interact();
            if (!Check(IsInventoryOpen() && Bag->OpenChest==N,TEXT("open"))) return;
            const FName Item=N ? TEXT("Stone") : TEXT("Wood");
            const int32 Slot=Bag->InventorySlots.IndexOfByPredicate([Item](const FERInventoryItem& V){return V.ItemID==Item;});
            if (!Check(Bag->StoreStack(Slot),TEXT("deposit"))) return;
            CloseInventory();
            DeployStation();
            if (!Check(Bag->Chests.Num()==N+1,TEXT("full protected"))) return;
        }
        const auto Before=Bag->Chests;
        if (!Check(TransferPlayer(true),TEXT("save"))) return;
        Bag->ClearChests();
        if (!Check(TransferPlayer(false) && Bag->Chests.Num()==2,TEXT("load"))) return;
        for (int32 N=0;N<2;++N)
        {
            auto& C=Bag->Chests[N];
            if (!Check(C.Actor.IsValid() && C.Id==Before[N].Id && C.Location.Equals(Before[N].Location,.1)
                && C.Items.Num()==1 && C.Items[0].ItemID==Before[N].Items[0].ItemID && C.Items[0].Quantity==Before[N].Items[0].Quantity,TEXT("restored"))) return;
        }
        Face(0);
        Interact();
        if (!Check(Bag->OpenChest==0 && Bag->WithdrawLast(),TEXT("withdraw"))) return;
        CloseInventory();
        DeployStation();
        if (!Check(Bag->Chests.Num()==1 && Bag->HasItem(Kit) && Bag->Chests[0].Items[0].ItemID==TEXT("Stone"),TEXT("independent"))) return;
        Face(0); Interact();
        FTimerHandle H;
        GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,[](){
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("ChestUI.png"),true,false);
        }),1.f,false);
        return;
    }

    if (FParse::Param(FCommandLine::Get(),TEXT("ERPolish")))
    {
        auto* Bag=InventoryComponent.Get();
        GetController()->SetControlRotation(FRotator(-23,GetControlRotation().Yaw,0));
        IConsoleManager::Get().FindConsoleVariable(TEXT("er.Weather.Rain"))->Set(.85f);
        IConsoleManager::Get().FindConsoleVariable(TEXT("er.Weather.Celsius"))->Set(5.f);
        const FName Chest(TEXT("StorageChest"));
        bool Good=Bag->AddItem(Chest,TEXT("Storage Chest"),1)==1 && Bag->AssignHotbarItem(8,Chest);
        Bag->SelectHotbarSlot(8);
        DeployStation();
        Good=Good && Bag->Chests.Num()==1 && Bag->Chests[0].Actor.IsValid() && !Bag->HasItem(Chest);
        UE_LOG(LogTemp,Display,TEXT("POLISH placement %d PIE %d"),int(Good),int(GetWorld()->WorldType==EWorldType::PIE));
        auto Later=[this](float Time,auto Run){
            FTimerHandle H;
            GetWorldTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,Run),Time,false);
        };
        Later(1.f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Chest.png"),true,false); });
        Later(2.f,[this,Bag,Chest,Good](){
            if (Good && Bag->Chests.Num()==1)
                GetController()->SetControlRotation((Bag->Chests[0].Location-GetPawnViewLocation()).Rotation());
            DeployStation();
            UE_LOG(LogTemp,Display,TEXT("POLISH packed %d"),int(Good && Bag->Chests.IsEmpty() && Bag->GetItemCount(Chest)==1));
            auto* PC=CastChecked<APlayerController>(GetController());
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::I,IE_Pressed,1.f,false,0));
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::I,IE_Released,0.f,false,0));
        });
        Later(2.6f,[this](){
            UE_LOG(LogTemp,Display,TEXT("POLISH I key %d"),int(IsInventoryOpen()));
            if (!IsInventoryOpen()) OpenInventory();
        });
        int32 Index=0;
        const bool NewTools=FParse::Param(FCommandLine::Get(),TEXT("ERNewTools"));
        const TArray<FName> PreviewIds=NewTools
            ? TArray<FName>{"StoneAxe","Binoculars","MetalPickaxe","StonePickaxe","FishingRod","TrailBoots"}
            : TArray<FName>{"BuildingHammer","Binoculars","StorageChest","MetalAxe","Shovel","Flashlight","TrailBoots"};
        for (FName Id : PreviewIds)
        {
            const float Start=3.f+Index++*3.3f;
            Later(Start,[this,Bag,Id,Chest](){
                if (Id!=Chest) Bag->AddItem(Id,Id.ToString(),1);
                const int32 Slot=Bag->InventorySlots.IndexOfByPredicate([Id](const FERInventoryItem& I){return I.ItemID==Id;});
                if (InventoryWidget && Slot>=0) { InventoryWidget->RefreshInventory(); InventoryWidget->SelectSlot(Slot); }
                EquipmentView->Inspect(Id,false,Id==TEXT("BuildingHammer") ? 90.f : 0.f);
            });
            Later(Start+2.6f,[this,Id,NewTools](){
                auto* RT=EquipmentView->Inspect(Id,false,0.f);
                if (!RT) { UE_LOG(LogTemp,Error,TEXT("POLISH missing %s"),*Id.ToString()); return; }
                TArray<FColor> Pixels;
                if (!RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) ||
                    Pixels.Num()!=RT->SizeX*RT->SizeY)
                {
                    UE_LOG(LogTemp,Error,TEXT("POLISH invalid pixels %s"),*Id.ToString());
                    return;
                }
                for (auto& Pixel:Pixels) Pixel.A=255;
                TArray64<uint8> Encoded;
                FImageUtils::PNGCompressImageArray(RT->SizeX,RT->SizeY,TArrayView64<const FColor>(Pixels.GetData(),Pixels.Num()),Encoded);
                if (Encoded.IsEmpty() || !FFileHelper::SaveArrayToFile(Encoded,*(FPaths::ProjectSavedDir()/(Id.ToString()+TEXT("_3D.png")))))
                    UE_LOG(LogTemp,Error,TEXT("POLISH export failed %s"),*Id.ToString());
                if (NewTools) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Id.ToString()+TEXT("_PIE.png")),true,false); else if (Id==TEXT("Binoculars")) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Inspect.png"),true,false);
            });
        }
        // Route a synthetic wheel event through the preview widget and its parent.
        auto Wheel=[this](bool OverImage)
        {
            for (TObjectIterator<UImage> It;It;++It)
            {
                if (It->GetWorld()!=GetWorld() || !It->GetCachedWidget().IsValid() ||
                    !Cast<UTextureRenderTarget2D>(It->GetBrush().GetResourceObject())) continue;
                if (!Cast<UScaleBox>(It->GetParent())) continue;
                auto& Slate=FSlateApplication::Get();
                FWidgetPath Layout;
                if (!Slate.GeneratePathToWidgetUnchecked(It->GetCachedWidget().ToSharedRef(),Layout,EVisibility::All) || !Layout.IsValid()) continue;
                const auto Geo=It->GetCachedGeometry();
                if (Geo.GetLocalSize().X<1 || Layout.Widgets.Num()<2) continue;
                const FVector2D Pos=Geo.LocalToAbsolute(Geo.GetLocalSize()*.5f+FVector2D(OverImage?0:Geo.GetLocalSize().X*.5f+12.f,0));
                const auto Hit=Slate.LocateWindowUnderMouse(Pos,Slate.GetInteractiveTopLevelWindows(),false,0);
                UE_LOG(LogTemp,Display,TEXT("POLISH physical hit %s"),Hit.IsValid()?*Hit.GetLastWidget()->GetTypeAsString():TEXT("none"));
                // GeneratePathToWidgetUnchecked only supplies layout. Routing needs a pointer slot per widget.
                TArray<FWidgetAndPointer> Route;
                const int32 Count=Layout.Widgets.Num()-(OverImage?0:1);
                for (int32 J=0;J<Count;++J) Route.Emplace(Layout.Widgets[J]);
                FWidgetPath Path{MakeArrayView(Route)};
                if (!Path.IsValid()) continue;
                FPointerEvent Input(0,Pos,Pos,TSet<FKey>(),EKeys::Invalid,-1.f,FModifierKeysState());
                const bool Ok=Slate.RouteMouseWheelOrGestureEvent(Path,Input).IsEventHandled();
                UE_LOG(LogTemp,Display,TEXT("POLISH wheel image=%d handled=%d hit=%s"),int(OverImage),int(Ok),*Path.GetLastWidget()->GetTypeAsString());
                return;
            }
            UE_LOG(LogTemp,Error,TEXT("POLISH wheel target missing"));
        };
        Later(7.5f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("BeforeWheel.png"),true,false); });
        Later(8.f,[Wheel](){ Wheel(true); });
        Later(9.1f,[Wheel](){ Wheel(false); });
        Later(9.48f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("AfterScroll.png"),true,false); });
        Later(26.f,[this,Bag](){
            bool Ok=Bag->AddItem(TEXT("DiveMask"),TEXT("Dive Mask"),1)==1 && Bag->ToggleGear(TEXT("DiveMask"));
            Ok=Ok && Bag->AddItem(TEXT("DiveTank"),TEXT("Tank"),1)==1 && Bag->ToggleGear(TEXT("DiveTank"));
            Ok=Ok && Bag->ToggleGear(TEXT("TrailBoots")) && Bag->HasBoots();
            if (InventoryWidget) InventoryWidget->RefreshInventory();
            UE_LOG(LogTemp,Display,TEXT("POLISH gear %d rain %.2f Celsius %.1f"),int(Ok),SurvivalComponent->RainIntensity,SurvivalComponent->AmbientCelsius);
        });
        Later(26.6f,[](){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Gear.png"),true,false); });
        Later(27.f,[this](){ CloseInventory(); UE_LOG(LogTemp,Display,TEXT("POLISH finished")); });
        return;
    }
    auto* B=InventoryComponent.Get();
    auto Give=[&](FName Id)
    {
        if (B->AddItem(Id,Id.ToString(),1)!=1 || !B->AssignHotbarItem(9,Id)) return false;
        B->SelectHotbarSlot(9);
        return true;
    };
    bool Ok=Give(TEXT("Flashlight"));
    UpdateFieldEquipment(.01f);
    Ok=Ok && FieldLamp && FieldLamp->IsVisible();
    const int32 Pos=B->ResolveSlot(9);
    B->WearTool(TEXT("Flashlight"),8);
    const FGuid Which=B->GetHotbarItem(9).Instance;
    Ok=Ok && B->DropStack(Pos) && B->PickUpNearby() && B->InventorySlots.ContainsByPredicate([Which](const FERInventoryItem& I){return I.Instance==Which && I.Durability==92;});
    Ok=Ok && Give(TEXT("Binoculars"));
    UpdateFieldEquipment(.01f);
    Ok=Ok && !FieldLamp->IsVisible() && FirstPersonCamera->FieldOfView==32.f && ThirdPersonCamera->FieldOfView==32.f;
    B->ClearHotbarSlot(9);
    UpdateFieldEquipment(.01f);
    Ok=Ok && FirstPersonCamera->FieldOfView==90.f;
    OpenInventory();
    Ok=Ok && IsInventoryOpen();
    CloseInventory();
    Ok=Ok && !IsInventoryOpen();
    UE_LOG(LogTemp,Display,TEXT("ER H1 Field %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
#endif
}