#include "ERH2PhysicalStructure.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AERH2PhysicalStructure::AERH2PhysicalStructure()
{
    PrimaryActorTick.bCanEverTick=false;
    SetReplicates(false);
    Meshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StructureMeshes"));
    SetRootComponent(Meshes);
    Meshes->SetMobility(EComponentMobility::Movable);
    Meshes->SetCollisionObjectType(ECC_WorldDynamic);
    Meshes->SetCollisionResponseToAllChannels(ECR_Block);
    Meshes->SetGenerateOverlapEvents(false);
    Meshes->SetCanEverAffectNavigation(false);
    Meshes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) Meshes->SetStaticMesh(Cube.Object);
}

bool AERH2PhysicalStructure::StageSnapshot(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
    const ERBuildingLayout::FClosedDoors& ClosedDoors)
{
    Deactivate();
    bReady=false;
    if(!Meshes || !Meshes->GetStaticMesh()) return false;
    std::vector<ERBuildingLayout::FBox> Boxes;
    if(!ERBuildingLayout::TryBuildGeometry(Snapshot,Boxes)) return false;
    std::vector<ERBuildingLayout::FBox> Panels;
    if(!ERBuildingLayout::TryDoorGeometry(Snapshot,ClosedDoors,Panels)) return false;
    Boxes.insert(Boxes.end(),Panels.begin(),Panels.end());
    Meshes->ClearInstances();
    for(const auto& Box:Boxes)
    {
        const FTransform Local(FQuat::Identity,FVector(Box.X,Box.Y,Box.Z),
            FVector(Box.SizeX/100,Box.SizeY/100,Box.SizeZ/100));
        if(Meshes->AddInstance(Local,false)==INDEX_NONE)
        {
            Meshes->ClearInstances();
            return false;
        }
    }
    bReady=true;
    return true;
}

void AERH2PhysicalStructure::PublishStaged()
{
    if(!bReady) return;
    Meshes->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    SetActorEnableCollision(true);
    SetActorHiddenInGame(false);
}

void AERH2PhysicalStructure::Deactivate()
{
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    if(Meshes) Meshes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
