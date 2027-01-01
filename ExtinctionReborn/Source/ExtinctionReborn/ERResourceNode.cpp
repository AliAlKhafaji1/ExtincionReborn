#include "ERResourceNode.h"
#include "ERWeatherSubsystem.h"

#include "ERAquatic.h"


#include "ERInventoryComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

// ====================================
// CONSTRUCTOR
// ====================================

AERResourceNode::AERResourceNode()
{
    PrimaryActorTick.bCanEverTick = false;
    for (const FString& Prefix : {FString(TEXT("Fiber")),FString(TEXT("Granite")),FString(TEXT("Trunk")),FString(TEXT("Stump"))})
    {
        const int32 Count=(Prefix=="Fiber" || Prefix=="Granite")?9:1;
        for (int32 I=1;I<=Count;++I)
        {
            const FString Name=Count==1?Prefix:Prefix+FString::FromInt(I);
            const FString Path=FString::Printf(TEXT("/Game/ExtinctionReborn/Effects/Harvest/%s.%s"),*Name,*Name);
            ConstructorHelpers::FObjectFinder<UStaticMesh> Part(*Path);
            Pieces.Add(Part.Object);
        }
    }

    ResourceMesh =
        CreateDefaultSubobject<UStaticMeshComponent>(
            TEXT("ResourceMesh")
        );

    SetRootComponent(ResourceMesh);

    ResourceMesh->SetCollisionEnabled(
        ECollisionEnabled::QueryAndPhysics
    );

    ResourceMesh->SetCollisionObjectType(
        ECC_WorldStatic
    );

    ResourceMesh->SetCollisionResponseToAllChannels(
        ECR_Block
    );

    ResourceMesh->SetGenerateOverlapEvents(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh>
        DefaultMesh(
            TEXT("/Engine/BasicShapes/Cube.Cube")
        );

    if (DefaultMesh.Succeeded())
    {
        ResourceMesh->SetStaticMesh(
            DefaultMesh.Object
        );
    }
}

// ====================================
// BEGIN AND END PLAY
// ====================================

void AERResourceNode::BeginPlay()
{
    Super::BeginPlay();
    if (IsLoose())
        ResourceMesh->SetReceivesDecals(false);
    FullMesh=ResourceMesh->GetStaticMesh();
    if (IsLoose() || ResourceType==ERResourceType::Fish || ResourceType==ERResourceType::Fiber || ResourceType==ERResourceType::Berries)
    {
        TInlineComponentArray<UPrimitiveComponent*> Parts(this);
        for (auto* Part : Parts)
        {
            Part->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
            Part->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
            Part->SetCanEverAffectNavigation(false);
        }
        ResourceMesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }

    MaxResources =
        FMath::Max(1, MaxResources);

    AmountPerGather =
        FMath::Max(1, AmountPerGather);

    RemainingResources = MaxResources;

    bDepleted = false;
}

void AERResourceNode::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    GetWorldTimerManager().ClearTimer(
        RespawnTimer
    );

    ResetDamage();
    Super::EndPlay(EndPlayReason);
}

// ====================================
// RESOURCE INFORMATION
// ====================================

FName AERResourceNode::GetResourceID() const
{
    switch (ResourceType)
    {
    case ERResourceType::Wood:
        return FName(TEXT("Wood"));

    case ERResourceType::Stone:
        return FName(TEXT("Stone"));

    case ERResourceType::Fiber:
        return FName(TEXT("Fiber"));

    case ERResourceType::Berries:
        return FName(TEXT("Berries"));

    case ERResourceType::Water:
        return FName(TEXT("Water"));

    case ERResourceType::Metal:
        return FName(TEXT("Metal"));

    case ERResourceType::Fish: return FName(TEXT("Fish"));
    case ERResourceType::Clay: return FName(TEXT("Clay"));
    case ERResourceType::Sand: return FName(TEXT("Sand"));
    case ERResourceType::Diamond: return FName(TEXT("Diamond"));
    case ERResourceType::Coal: return FName(TEXT("Coal"));
    case ERResourceType::Iron: return FName(TEXT("Iron"));
    case ERResourceType::Copper: return FName(TEXT("Copper"));
    case ERResourceType::Gold: return FName(TEXT("Gold"));
    case ERResourceType::Silver: return FName(TEXT("Silver"));
    case ERResourceType::Crystal: return FName(TEXT("Crystal"));
    case ERResourceType::RareMineral: return FName(TEXT("RareMineral"));
    case ERResourceType::Leather: return FName(TEXT("Leather"));
    case ERResourceType::Wool: return FName(TEXT("Wool"));
    case ERResourceType::Bone: return FName(TEXT("Bone"));
    default:
        return NAME_None;
    }
}

FString AERResourceNode::GetResourceName() const
{
    return GetResourceID().ToString();
}

int32 AERResourceNode::GetMaxStack() const
{
    switch (ResourceType)
    {
    case ERResourceType::Berries:
        return 50;

    case ERResourceType::Water:
        return 10;

    default:
        return 100;
    }
}

bool AERResourceNode::IsAvailable() const
{
    return !bDepleted &&
        RemainingResources > 0;
}

FString AERResourceNode::GetInteractionText() const
{
    if (!IsAvailable())
    {
        return TEXT("Resource depleted");
    }

    return FString::Printf(
        TEXT("[ E ] Gather %s"),
        *GetResourceName()
    );
}

// ====================================
// GATHER RESOURCE
// ====================================

bool AERResourceNode::GatherResource(
    UERInventoryComponent* Inventory)
{
    if (!IsValid(Inventory) ||
        !IsAvailable())
    {
        return false;
    }

    const FName ItemID =
        GetResourceID();

    if (ItemID.IsNone())
    {
        return false;
    }

    if (NeedsAxe())
    {
        const auto Axe=Inventory->GetHotbarItem(Inventory->ActiveHotbarIndex);
        if ((Axe.ItemID!="MetalAxe" && Axe.ItemID!="StoneAxe") || Axe.Durability<=0) return false;
    }
    if (NeedsPickaxe())
    {
        const auto Pick = Inventory->GetHotbarItem(Inventory->ActiveHotbarIndex);
        if ((Pick.ItemID!="StonePickaxe" && Pick.ItemID!="MetalPickaxe") || Pick.Durability<=0) return false;
    }
    auto* Ecology=ItemID=="Fish" && !IsLoose() && ActorHasTag("ER_LilyPool")
        ? GetWorld()->GetSubsystem<UERAquaticSubsystem>() : nullptr;
    const int32 Limit=Ecology ? FMath::Min(RemainingResources,Ecology->FishingLimit(GetActorLocation())) : RemainingResources;
    if(Limit<=0) return false;
    const int32 AddedAmount = IsLoose() ? Inventory->AddItem(ItemID,GetResourceName(),RemainingResources,GetMaxStack()) : Inventory->Harvest(
        ItemID, GetResourceName(), AmountPerGather, Limit, GetMaxStack());

    if(Ecology && AddedAmount>0) Ecology->LandCatch(GetActorLocation(),AddedAmount);
    if (AddedAmount <= 0)
    {
        return false;
    }

    RemainingResources =
        FMath::Max(
            0,
            RemainingResources - AddedAmount
        );

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Resource: Gathered %d %s. Remaining: %d"),
        AddedAmount,
        *GetResourceName(),
        RemainingResources
    );

    const FVector Away=Inventory->GetOwner()?GetActorLocation()-Inventory->GetOwner()->GetActorLocation():FVector::ForwardVector;
    if (!IsLoose()) ShowDamage(Away);
    if (RemainingResources <= 0)
    {
        DepleteResource();
    }

    return true;
}

// ====================================
// DEPLETE RESOURCE
// ====================================

void AERResourceNode::DepleteResource()
{
    bDepleted = true;
    RemainingResources = 0;

    SetActorHiddenInGame(!Falling && !ActorHasTag(TEXT("ER_LilyPool")));
    SetActorEnableCollision(false);

    if (bCanRespawn)
    {
        GetWorldTimerManager().SetTimer(
            RespawnTimer,
            this,
            &AERResourceNode::RespawnResource,
            FMath::Max(0.1f, RespawnTime) * ((ResourceType==ERResourceType::Fiber || ResourceType==ERResourceType::Berries) && GetWorld()->GetSubsystem<UERWeatherSubsystem>() ? FMath::Lerp(1.7f,.72f,GetWorld()->GetSubsystem<UERWeatherSubsystem>()->Soil61) : 1.f),
            false
        );
    }
}

// ====================================
// RESPAWN RESOURCE
// ====================================

void AERResourceNode::RespawnResource()
{
    RemainingResources = MaxResources;

    bDepleted = false;

    ResetDamage();
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Resource: %s respawned"),
        *GetResourceName()
    );
}

void AERResourceNode::ShowDamage(FVector Away)
{
    if (!FullMesh || Pieces.Num()!=20 || GetNetMode()==NM_DedicatedServer) return;
    const FName Model=FullMesh->GetFName();
    const bool Fern=Model=="SM_wdvlditia_VarA" && ResourceType==ERResourceType::Fiber;
    const bool Granite=Model=="pkjsG_tier_0" && NeedsPickaxe();
    if ((Fern || Granite) && RemainingResources>0)
    {
        const int32 Stage=FMath::Clamp(int32(10LL*(MaxResources-RemainingResources)/FMath::Max(1,MaxResources)),1,9);
        if (auto* Next=Pieces[(Fern?0:9)+Stage-1].Get())
        {
            ResourceMesh->SetMobility(EComponentMobility::Movable);
            ResourceMesh->SetStaticMesh(Next);
        }
        return;
    }
    if (Model!="SM_BlackAlder_Forest_01" || ResourceType!=ERResourceType::Wood ||
        RemainingResources>0 || !Pieces[18] || !Pieces[19]) return;
    const FTransform Base=ResourceMesh->GetComponentTransform();
    const FVector Pivot=Base.TransformPosition(FVector(0,0,65));
    const FVector Axis=FVector::CrossProduct(FVector::UpVector,Away.GetSafeNormal2D()).GetSafeNormal(UE_SMALL_NUMBER,FVector::RightVector);
    ResourceMesh->SetMobility(EComponentMobility::Movable);
    ResourceMesh->SetStaticMesh(Pieces[19]);
    Falling=NewObject<UStaticMeshComponent>(this,NAME_None,RF_Transient);
    Falling->SetStaticMesh(Pieces[18]);
    Falling->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Falling->SetCanEverAffectNavigation(false);
    Falling->SetWorldTransform(Base);
    Falling->RegisterComponent();
    const double Start=GetWorld()->GetTimeSeconds();
    GetWorldTimerManager().SetTimer(FallTimer,FTimerDelegate::CreateWeakLambda(this,[this,Base,Pivot,Axis,Start]()
    {
        const double Age=GetWorld()->GetTimeSeconds()-Start;
        if (Age>=15.0 || !IsValid(Falling))
        {
            GetWorldTimerManager().ClearTimer(FallTimer);
            if (IsValid(Falling)) Falling->DestroyComponent();
            Falling=nullptr;
            return;
        }
        const double T=FMath::Min(1.,Age/2.35);
        const double Landing=FMath::Max(0.,Age-2.35);
        const double Bounce=.036*FMath::Abs(FMath::Sin(11.*Landing))*FMath::Exp(-5.*Landing);
        const FQuat Tilt(Axis,1.572*T*T-Bounce);
        const double Settle=FMath::SmoothStep(2.19,2.52,Age);
        const double Fade=FMath::SmoothStep(9.,15.,Age);
        const FVector Sink=FVector::UpVector*((Pivot.Z-Base.GetLocation().Z)*.64*Settle+
            (Pieces[18]->GetBounds().BoxExtent.GetMax()*Base.GetScale3D().GetAbsMax()*.55+85.)*Fade);
        Falling->SetWorldLocationAndRotation(Pivot+Tilt.RotateVector(Base.GetLocation()-Pivot)-Sink,Tilt*Base.GetRotation());
    }),1.f/60.f,true);
}

void AERResourceNode::ResetDamage()
{
    GetWorldTimerManager().ClearTimer(FallTimer);
    if (IsValid(Falling)) Falling->DestroyComponent();
    Falling=nullptr;
    if (FullMesh && ResourceMesh->GetStaticMesh()!=FullMesh) ResourceMesh->SetStaticMesh(FullMesh);
}
