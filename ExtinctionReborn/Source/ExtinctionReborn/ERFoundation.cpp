#include "ERCharacter.h"
#include "ERPlayerSave.h"
#include "ERCraftingComponent.h"
#include "Camera/CameraComponent.h"
#include "ERSurvivalComponent.h"
#include "Materials/MaterialInterface.h"
#include "ERInventoryComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace ERBuild
{
constexpr int32 Cost = 8;
constexpr float Side = 300.f;
constexpr float Reach = 520.f;
const FName Tag(TEXT("ERWoodFoundation"));

AStaticMeshActor* Create(UWorld* World, FVector At, bool Preview)
{
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return nullptr;
    FActorSpawnParameters Args;
    Args.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Args.ObjectFlags |= RF_Transient;
    auto* Actor = World->SpawnActor<AStaticMeshActor>(At, FRotator::ZeroRotator, Args);
    if (!Actor) return nullptr;
    auto* Mesh = Actor->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Actor->SetActorEnableCollision(!Preview);
    Mesh->SetCollisionProfileName(Preview ? TEXT("NoCollision") : TEXT("BlockAll"));
    Mesh->SetStaticMesh(Cube);
    Mesh->SetWorldScale3D(FVector(Side/100,Side/100,Preview ? .025 : .2));
    Mesh->SetCastShadow(!Preview);
    if (!Preview)
    {
        Actor->Tags.Add(Tag);
        if(auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ExtinctionReborn/Equipment/CraftSeries/StoneAxe/StoneAxe/Materials/dark_wood.dark_wood"))) Mesh->SetMaterial(0,Wood);
    }
    return Actor;
}
}

void AERCharacter::ToggleFoundation()
{
    if (IsValid(FoundationPreview)) { CancelFoundation(); return; }
    if (IsInventoryOpen() || !HasAuthority()) return;
    FoundationPreview = ERBuild::Create(GetWorld(),GetActorLocation(),true);
    UpdateFoundation();
}

void AERCharacter::CancelFoundation()
{
    if (IsValid(FoundationPreview)) FoundationPreview->Destroy();
    FoundationPreview = nullptr;
    if (GEngine) GEngine->RemoveOnScreenDebugMessage(87104);
}

bool AERCharacter::FoundationSite(FVector Aim,FVector& Result) const
{
    using namespace ERBuild;
    const FVector Origin=GetActorLocation();
    if (FVector::Dist2D(Aim,Origin)>Reach) return false;
    FVector Center=Aim;
    double Best=80.0;
    bool Snapped=false;
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        if (!It->ActorHasTag(Tag)) continue;
        for (const FVector& D : {FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)})
        {
            const FVector Candidate=It->GetActorLocation()+D*Side;
            const double Gap=FVector::Dist2D(Aim,Candidate);
            if (Gap<Best) { Best=Gap; Center=Candidate; Snapped=true; }
        }
    }
    FCollisionQueryParams Q(SCENE_QUERY_STAT(ERFoundationGround),false,this);
    double MinZ=BIG_NUMBER, MaxZ=-BIG_NUMBER;
    for (int X=-1; X<=1; ++X)
    for (int Y=-1; Y<=1; ++Y)
    {
        FVector P(Center.X+X*147.,Center.Y+Y*147.,Origin.Z+40.);
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,300),ECC_Visibility,Q)
            || Hit.ImpactNormal.Z<.97 || !Hit.GetActor() || Hit.GetActor()->ActorHasTag(Tag)
            || Hit.GetComponent()->GetCollisionObjectType()!=ECC_WorldStatic) return false;
        MinZ=FMath::Min(MinZ,Hit.ImpactPoint.Z);
        MaxZ=FMath::Max(MaxZ,Hit.ImpactPoint.Z);
    }
    if (MaxZ-MinZ>12.) return false;
    if (!Snapped) Center.Z=MinZ+9.;
    if (Center.Z-10.>MinZ+.1 || Center.Z+10.<MaxZ+3. || FVector::Dist(Center,Origin)>Reach) return false;
    Result=Center;
    const double Bottom=MaxZ+1., Top=Center.Z+10.+185.;
    const FVector Box(Center.X,Center.Y,(Top+Bottom)*.5);
    FCollisionQueryParams Block(SCENE_QUERY_STAT(ERFoundationClearance),false);
    return !GetWorld()->OverlapAnyTestByObjectType(Box,FQuat::Identity,
        FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
        FCollisionShape::MakeBox(FVector(149,149,(Top-Bottom)*.5)),Block);
}

FVector AERCharacter::FoundationAim() const
{
    return GetActorLocation()+FRotator(0,GetControlRotation().Yaw,0).Vector()*340.;
}

void AERCharacter::UpdateFoundation()
{
    if (!IsValid(FoundationPreview)) return;
    if (IsInventoryOpen()) { CancelFoundation(); return; }
    FVector At=FoundationAim();
    const bool Site=FoundationSite(FoundationAim(),At);
    const bool Enough=InventoryComponent && InventoryComponent->GetItemCount(TEXT("Wood"))>=ERBuild::Cost;
    FoundationPreview->SetActorHiddenInGame(!Site);
    if (Site) FoundationPreview->SetActorLocation(At+FVector(0,0,10));
    if (GEngine) GEngine->AddOnScreenDebugMessage(87104,.2f,Site&&Enough ? FColor::Green:FColor::Orange,
        !Site ? TEXT("Foundation: blocked or uneven | H cancel") :
        !Enough ? TEXT("Foundation: need 8 wood | H cancel") : TEXT("Foundation: 8 wood | Enter place | H cancel"));
}

bool AERCharacter::PlaceFoundation(FVector Aim)
{
    FVector At;
    if (!HasAuthority() || IsInventoryOpen() || !InventoryComponent ||
        InventoryComponent->GetItemCount(TEXT("Wood"))<ERBuild::Cost || !FoundationSite(Aim,At)) return false;
    int32 Floors=0;
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
        if(It->ActorHasTag(ERBuild::Tag) && ++Floors>=1024) return false;
    auto* Tile=ERBuild::Create(GetWorld(),At,false);
    if (!Tile) return false;
    if (!InventoryComponent->RemoveItem(TEXT("Wood"),ERBuild::Cost)) { Tile->Destroy(); return false; }
    return true;
}

void AERCharacter::ConfirmFoundation()
{
    if (IsValid(FoundationPreview) && PlaceFoundation(FoundationAim())) CancelFoundation();
}

void AERCharacter::TestFoundation()
{
#if !UE_BUILD_SHIPPING
    auto* Bag=InventoryComponent.Get();
    const FVector Origin=GetActorLocation();
    const int32 Initial=Bag->GetItemCount(TEXT("Wood"));
    Bag->AddItem(TEXT("Wood"),TEXT("Wood"),24);
    const int32 Start=Bag->GetItemCount(TEXT("Wood"));
    bool Pass=false;
    for (int I=0;I<8;++I)
    {
        FVector Aim=Origin+FRotator(0,45.*I,0).Vector()*320.;
        FVector At;
        if (!FoundationSite(Aim,At)) continue;
        ToggleFoundation();
        const bool Ghost=IsValid(FoundationPreview) && !FoundationPreview->GetActorEnableCollision();
        CancelFoundation();
        const bool Cleared=!IsValid(FoundationPreview);
        const bool Spent=Bag->RemoveItem(TEXT("Wood"),Start-7);
        const bool Poor=Spent && !PlaceFoundation(Aim) && Bag->GetItemCount(TEXT("Wood"))==7;
        Bag->AddItem(TEXT("Wood"),TEXT("Wood"),Start-7);
        const bool TooFar=!PlaceFoundation(Origin+FVector(1200,0,0));
        const bool Built=PlaceFoundation(Aim);
        const bool Blocked=!PlaceFoundation(Aim);
        FVector Snap;
        bool Joined=false;
        for (FVector D : {FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)})
        {
            FVector Other=At+D*300.;
            if (FoundationSite(Other+D*12.,Snap) && Snap.Equals(Other,.1)){Joined=true;break;}
        }
        Pass=Ghost && Cleared && Poor && TooFar && Built && Blocked && Joined && Bag->GetItemCount(TEXT("Wood"))==Start-8;
        break;
    }
#if WITH_DEV_AUTOMATION_TESTS
    if(Pass && FParse::Param(FCommandLine::Get(),TEXT("ERCheckSave")) && FParse::Param(FCommandLine::Get(),TEXT("ERCamp58")))
    {
        Bag->AddItem("Wood",TEXT("Wood"),30);
        BuildCabin();
        Bag->AddItem("Fiber",TEXT("Fiber"),1);
        GrowFood();
        auto* Data=NewObject<UERPlayerSave>();
        RecordCamp(Data);
        bool Saved=TransferPlayer(true) && TransferPlayer(false);
        int BeforeCrop=Bag->GetItemCount("Berries");
        GrowFood();
        bool Early=Bag->GetItemCount("Berries")==BeforeCrop;
        for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
            if(It->ActorHasTag("Crop58")) It->Tags[1]="0";
        GrowFood();
        UE_LOG(LogTemp,Display,TEXT("CAMP58 earlyBlocked=%d harvest=%d"),Early,Bag->GetItemCount("Berries")-BeforeCrop);
        Bag->AddItem("Campfire",TEXT("Campfire"),1,10);
        Bag->AssignHotbarItem(7,"Campfire");
        Bag->SelectHotbarSlot(7);
        for(int I=0;I<8 && !Bag->StationLocked("Campfire");I++)
        {
            GetController()->SetControlRotation(FRotator(-25,45.*I,0));
            DeployStation();
        }
        Bag->AddItem("RawMeat",TEXT("Raw Meat"),1,50);
        OpenInventory();
        CloseInventory();
        auto* Craft=FindComponentByClass<UERCraftingComponent>();
        if(!Craft) Craft=NewObject<UERCraftingComponent>(this);
        bool Cook=Craft && Craft->Enqueue("CookedMeat",1,Bag);
        Craft->Advance(3,Bag);
        Cook=Cook && !Bag->HasItem("CookedMeat");
        Craft->Advance(1,Bag);
        Cook=Cook && Bag->HasItem("CookedMeat");
        SurvivalComponent->Hunger=40;
        bool Ate=Bag->AssignHotbarItem(6,"CookedMeat") && Bag->UseHotbarSlot(6);
        Bag->AddItem("MetalAxe",TEXT("Metal Axe"),1,1);
        Bag->AssignHotbarItem(5,"MetalAxe");
        Bag->SelectHotbarSlot(5);
        GetController()->SetControlRotation(FRotator(0,0,0));
        for(TActorIterator<AActor> It(GetWorld());It;++It)
        {
            if(!It->ActorHasTag("Game58") || It->GetComponentsBoundingBox(true).GetSize().Z>170) continue;
            AActor* Game=*It;
            const int Before=Bag->GetItemCount("RawMeat");
            FTimerHandle Swing,Check;
            GetWorldTimerManager().SetTimer(Swing,FTimerDelegate::CreateWeakLambda(this,[this,Game](){
                if(!IsValid(Game))return;
                auto* Cam=bFirstPerson?FirstPersonCamera.Get():ThirdPersonCamera.Get();
                FVector Aim=Cam->GetComponentLocation()+Cam->GetForwardVector()*(FVector::Distance(Cam->GetComponentLocation(),GetPawnViewLocation())+130);
                Game->SetActorLocation(Game->GetActorLocation()+Aim-Game->GetComponentsBoundingBox(true).GetCenter());
                PrimaryStrike();
            }),.4f,false);
            GetWorldTimerManager().SetTimer(Check,FTimerDelegate::CreateWeakLambda(this,[this,Before](){
                UE_LOG(LogTemp,Display,TEXT("CAMP58 hunt yield=%d"),InventoryComponent->GetItemCount("RawMeat")-Before);
            }),1.2f,false);
            break;
        }
        int Hunt=0,House=0;
        for(TActorIterator<AActor> It(GetWorld());It;++It){Hunt+=It->ActorHasTag("Game58");House+=It->ActorHasTag("Cabin58");}
        UE_LOG(LogTemp,Display,TEXT("CAMP58 houses=%d crops=%d saved=%d fire=%d cook=%d eat=%d hunger=%.1f hunt=%d"),House,Data->Crops58.Num(),Saved,Bag->StationLocked("Campfire"),Cook,Ate,SurvivalComponent->Hunger,Hunt);
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("ER H2 %s initial=%d start=%d left=%d"),Pass?TEXT("PASS"):TEXT("FAIL"),Initial,Start,Bag->GetItemCount(TEXT("Wood")));
#endif
}

namespace ERBuild
{
void Tips(const FString& Text)
{
    if(GEngine) GEngine->AddOnScreenDebugMessage(581,4,FColor::White,Text);
}
void Cabin(AStaticMeshActor* Floor,int Facing)
{
    Floor->Tags.Add("Cabin58");
    Floor->Tags.Add(*FString::FromInt(Facing));
    const FRotator Yaw(0,Facing*90.,0);
    auto Part=[&](FVector Offset,FVector Size,double Roll=0.)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(Floor);
        Piece->SetMobility(EComponentMobility::Movable);
        Piece->SetStaticMesh(Floor->GetStaticMeshComponent()->GetStaticMesh());
        Piece->SetMaterial(0,Floor->GetStaticMeshComponent()->GetMaterial(0));
        Piece->SetCollisionProfileName(TEXT("BlockAll"));
        Piece->SetWorldTransform(FTransform(Yaw.Quaternion()*FRotator(0,0,Roll).Quaternion(),
            Floor->GetActorLocation()+Yaw.RotateVector(Offset),Size*.01));
        Piece->AttachToComponent(Floor->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
        Piece->RegisterComponent();
    };
    for(int I=0;I<12;++I)
    {
        double Z=20+20*I;
        Part({-144,0,Z},{12,300,19.8});
        for(int Sign:{-1,1})
        {
            if(I<5 || I>8) Part({0,Sign*144.,Z},{276,12,19.8});
            else for(int Edge:{-1,1}) Part({Edge*95.,Sign*144.,Z},{86,12,19.8});
            Part({144,Sign*105.,Z},{12,90,19.8});
        }
    }
    Part({144,0,240},{12,120,20});
    for(int Sign:{-1,1})
    {
        Part({0,Sign*82.,296},{330,188,12},Sign*28.);
        for(int I=0;I<8;++I) Part({Sign*144.,0,255.+10*I},{12,284.-36*I,10});
    }
}
AStaticMeshActor* Crop(UWorld* W,FVector At,double Seconds)
{
    auto* Plant=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fab/Megascans/Plants/Lady_Fern_wdvlditia/Raw/wdvlditia_tier_0/StaticMeshes/SM_wdvlditia_VarA.SM_wdvlditia_VarA"));
    if(!Plant) return nullptr;
    auto* A=Create(W,At,true);
    if(!A) return nullptr;
    A->Tags.Add("Crop58");
    A->Tags.Add(*FString::SanitizeFloat(W->GetTimeSeconds()+Seconds));
    A->GetStaticMeshComponent()->SetStaticMesh(Plant);
    A->GetStaticMeshComponent()->SetCastShadow(true);
    A->SetActorScale3D(FVector(Seconds>0?.34:1.));
    if(Seconds>0)
    {
        FTimerHandle Grow;
        W->GetTimerManager().SetTimer(Grow,FTimerDelegate::CreateWeakLambda(A,[A](){A->SetActorScale3D(FVector::OneVector);}),Seconds,false);
    }
    return A;
}
double Remaining(AActor* A)
{
    return FMath::Clamp(FCString::Atod(*A->Tags[1].ToString())-A->GetWorld()->GetTimeSeconds(),0.,90.);
}
}
void AERCharacter::BuildCabin()
{
    using namespace ERBuild;
    if(!HasAuthority() || IsInventoryOpen() || !SurvivalComponent->IsAlive()) return;
    AStaticMeshActor* Best=nullptr;
    double Dist=490.;
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
        if(It->ActorHasTag(Tag) && !It->ActorHasTag("Cabin58"))
        {
            double D=FVector::Dist(GetActorLocation(),It->GetActorLocation());
            if(D<Dist){Best=*It;Dist=D;}
        }
    if(!Best) return Tips(TEXT("H + Enter: place a floor first (8 wood)"));
    const FVector At=Best->GetActorLocation();
    if(GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,182),FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeBox(FVector(149,149,171)),FCollisionQueryParams(NAME_None,false,Best)))
        return Tips(TEXT("Clear the floor and stand outside"));
    if(!InventoryComponent->RemoveItem("Wood",20)) return Tips(TEXT("Cabin needs 20 wood"));
    Cabin(Best,FMath::RoundToInt((GetActorLocation()-At).Rotation().Yaw/90.));
    Tips(TEXT("Cabin built | F6 save"));
}
void AERCharacter::GrowFood()
{
    using namespace ERBuild;
    if(!HasAuthority() || IsInventoryOpen() || !SurvivalComponent->IsAlive()) return;
    FVector Point=GetActorLocation()+FRotator(0,GetControlRotation().Yaw,0).Vector()*155.;
    int Count=0;
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        if(!It->ActorHasTag("Crop58")) continue;
        ++Count;
        if(FVector::Dist(It->GetActorLocation(),Point)>170.) continue;
        if(Remaining(*It)>0) return Tips(FString::Printf(TEXT("Harvest in %.0f s"),Remaining(*It)));
        if(InventoryComponent->AddItem("Berries",TEXT("Berries"),4,50)==0) return Tips(TEXT("Bag full"));
        It->Destroy();
        return Tips(TEXT("Berries harvested"));
    }
    FHitResult Hit;
    if(Count>=256 || !GetWorld()->LineTraceSingleByChannel(Hit,Point,Point-FVector(0,0,185),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
        || Hit.ImpactNormal.Z<.9 || Hit.GetComponent()->GetCollisionObjectType()!=ECC_WorldStatic || Hit.GetActor()->ActorHasTag(Tag)) return Tips(TEXT("Find clear soil"));
    if(!InventoryComponent->HasItem("Berries") && !InventoryComponent->HasItem("Fiber")) return Tips(TEXT("Need berries or fiber"));
    if(auto* A=Crop(GetWorld(),Hit.ImpactPoint,90))
    {
        if(!InventoryComponent->RemoveItem("Berries",1) && !InventoryComponent->RemoveItem("Fiber",1)){A->Destroy();return;}
        Tips(TEXT("Planted | Y to harvest in 90 s"));
    }
}
void AERCharacter::RecordCamp(UERPlayerSave* Data)
{
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        if(It->ActorHasTag(ERBuild::Tag))
        {
            bool Built=It->ActorHasTag("Cabin58");
            Data->Floors58.Emplace(FRotator(0,Built?90.*FCString::Atoi(*It->Tags.Last().ToString()):0.,0),It->GetActorLocation(),FVector(Built?2.:1.));
        }
        if(It->ActorHasTag("Crop58")) Data->Crops58.Emplace(It->GetActorLocation(),ERBuild::Remaining(*It));
    }
}
void AERCharacter::RestoreCamp(UERPlayerSave* Data)
{
    CancelFoundation();
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
        if(It->ActorHasTag(ERBuild::Tag) || It->ActorHasTag("Crop58")) It->Destroy();
    for(const auto& F:Data->Floors58)
        if(auto* A=ERBuild::Create(GetWorld(),F.GetLocation(),false))
            if(F.GetScale3D().X>1.) ERBuild::Cabin(A,FMath::RoundToInt(F.Rotator().Yaw/90.));
    for(auto C:Data->Crops58) ERBuild::Crop(GetWorld(),FVector(C),C.W);
}
