
#include "ERResourceNode.h"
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

    const int32 AddedAmount = Inventory->Harvest(
        ItemID, GetResourceName(), AmountPerGather, RemainingResources, GetMaxStack());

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

    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);

    if (bCanRespawn)
    {
        GetWorldTimerManager().SetTimer(
            RespawnTimer,
            this,
            &AERResourceNode::RespawnResource,
            FMath::Max(0.1f, RespawnTime),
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

    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Resource: %s respawned"),
        *GetResourceName()
    );
}
