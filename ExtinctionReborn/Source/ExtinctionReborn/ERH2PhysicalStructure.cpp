#include "ERH2PhysicalStructure.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AERH2PhysicalStructure::AERH2PhysicalStructure()
{
    PrimaryActorTick.bCanEverTick=false;
    SetReplicates(false);
    Meshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StructureMeshes"));
    StoneMeshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StoneMeshes"));
    MetalMeshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("MetalMeshes"));
    SetRootComponent(Meshes);
    StoneMeshes->SetupAttachment(Meshes);
    MetalMeshes->SetupAttachment(Meshes);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
    {
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionObjectType(ECC_WorldDynamic);
        Component->SetCollisionResponseToAllChannels(ECR_Block);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(Cube.Succeeded()) Component->SetStaticMesh(Cube.Object);
    }
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
}

void AERH2PhysicalStructure::ConfigureMaterials(UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal)
{
    if(Wood) Meshes->SetMaterial(0,Wood);
    if(Stone) StoneMeshes->SetMaterial(0,Stone);
    if(Metal) MetalMeshes->SetMaterial(0,Metal);
}

bool AERH2PhysicalStructure::StageSnapshot(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
    const ERBuildingLayout::FClosedDoors& ClosedDoors,const ERBuildingLayout::FUpgradeState& Upgrades)
{
    using namespace ERBuildingLayout;
    Deactivate();
    bReady=false;
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
    {
        if(!Component || !Component->GetStaticMesh()) return false;
        Component->ClearInstances();
    }
    std::vector<FTierBox> Boxes;
    if(!TryBuildTierGeometry(Snapshot,ClosedDoors,Upgrades,Boxes)) return false;
    for(const auto& Entry:Boxes)
    {
        const auto& Box=Entry.Box;
        auto* Component=Entry.Tier==EBuildTier::Metal?MetalMeshes.Get():
            Entry.Tier==EBuildTier::Stone?StoneMeshes.Get():Meshes.Get();
        const FTransform Local(FQuat::Identity,FVector(Box.X,Box.Y,Box.Z),
            FVector(Box.SizeX/100,Box.SizeY/100,Box.SizeZ/100));
        if(Component->AddInstance(Local,false)==INDEX_NONE)
        {
            for(auto* C:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()}) C->ClearInstances();
            return false;
        }
    }
    bReady=true;
    return true;
}

void AERH2PhysicalStructure::PublishStaged()
{
    if(!bReady) return;
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
        Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    SetActorEnableCollision(true);
    SetActorHiddenInGame(false);
}

void AERH2PhysicalStructure::Deactivate()
{
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
        if(Component) Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
