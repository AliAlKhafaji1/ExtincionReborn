#include "ERH2StructurePreview.h"
#include "ERBuildingGeometry.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AERH2StructurePreview::AERH2StructurePreview()
{
    PrimaryActorTick.bCanEverTick = false;
    PreviewMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("PreviewMeshes"));
    SetRootComponent(PreviewMeshes);
    PreviewMeshes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PreviewMeshes->SetGenerateOverlapEvents(false);
    PreviewMeshes->SetCanEverAffectNavigation(false);
    PreviewMeshes->SetHiddenInGame(true);
    SetActorEnableCollision(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded())
        PreviewMeshes->SetStaticMesh(Cube.Object);
}

void AERH2StructurePreview::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    if (!PreviewMeshes) return;
    PreviewMeshes->ClearInstances();
    if (!bShowDemoHouse || !PreviewMeshes->GetStaticMesh()) return;

    std::vector<ERBuildingLayout::FBox> Boxes;
    if (!ERBuildingLayout::TryBuildGeometry(ERBuildingLayout::MakeDemoHouse(bShowRoof), Boxes)) return;

    // Engine BasicShapes cube is 100 cm on each side. All transforms relative to actor.
    for (const auto& Box : Boxes)
    {
        const FVector Center(Box.X, Box.Y, Box.Z);
        const FVector Scale(Box.SizeX / 100.0, Box.SizeY / 100.0, Box.SizeZ / 100.0);
        PreviewMeshes->AddInstance(FTransform(FQuat::Identity, Center, Scale), false);
    }
}
