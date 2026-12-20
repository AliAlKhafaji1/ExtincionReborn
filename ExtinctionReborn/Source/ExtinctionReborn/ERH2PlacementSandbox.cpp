#include "ERH2PlacementSandbox.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const TCHAR* Describe(ERBuildingLayout::EBuildStatus Result)
    {
        using S=ERBuildingLayout::EBuildStatus;
        switch(Result)
        {
        case S::Success: return TEXT("Valid");
        case S::NoSnap: return TEXT("No nearby snap point");
        case S::OutOfReach: return TEXT("Out of reach");
        case S::Occupied: return TEXT("Already occupied");
        case S::Unsupported: return TEXT("Needs support");
        case S::Missing: return TEXT("Selected piece not found");
        case S::WouldRemoveSupport: return TEXT("Piece still supports another part");
        default: return TEXT("Invalid request");
        }
    }
}

AERH2PlacementSandbox::AERH2PlacementSandbox()
{
    PrimaryActorTick.bCanEverTick=false;
#if WITH_EDITORONLY_DATA
    bIsEditorOnlyActor=true;
#endif
    Meshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("SandboxMeshes"));
    SetRootComponent(Meshes);
    Meshes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Meshes->SetGenerateOverlapEvents(false);
    Meshes->SetCanEverAffectNavigation(false);
    Meshes->SetHiddenInGame(true);
    SetActorEnableCollision(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Cube.Succeeded()) Meshes->SetStaticMesh(Cube.Object);
}

void AERH2PlacementSandbox::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Display(Layout.Capture());
    Status=TEXT("Edit local source/target, then Preview or Confirm.");
}

ERBuildingLayout::FBuildRequest AERH2PlacementSandbox::MakeRequest() const
{
    using namespace ERBuildingLayout;
    return {static_cast<EBuildPart>(Part),bRemove?EBuildAction::Remove:EBuildAction::Place,
            {SourceLocalCm.X,SourceLocalCm.Y,SourceLocalCm.Z},
            {TargetLocalCm.X,TargetLocalCm.Y,TargetLocalCm.Z}};
}

void AERH2PlacementSandbox::Display(const ERBuildingLayout::FOccupancySnapshot& Snapshot)
{
    if (!Meshes || !Meshes->GetStaticMesh()) return;
    std::vector<ERBuildingLayout::FBox> Boxes;
    if (!ERBuildingLayout::TryBuildGeometry(Snapshot,Boxes)) return;
    Meshes->ClearInstances();
    for (const auto& Box : Boxes)
        Meshes->AddInstance(FTransform(FQuat::Identity,FVector(Box.X,Box.Y,Box.Z),
            FVector(Box.SizeX/100,Box.SizeY/100,Box.SizeZ/100)),false);
}

void AERH2PlacementSandbox::PreviewChange()
{
    using namespace ERBuildingLayout;
    FOccupancySnapshot Proposed;
    const auto Result=PreviewPlacement(Layout,MakeRequest(),Proposed);
    if(Result==EBuildStatus::Success)
    {
        Display(Proposed);
        Status=TEXT("Preview only; Confirm to apply.");
    }
    else
    {
        Display(Layout.Capture());
        Status=Describe(Result);
    }
}

void AERH2PlacementSandbox::ConfirmChange()
{
    using namespace ERBuildingLayout;
    const auto Result=ApplyPlacement(Layout,MakeRequest());
    Display(Layout.Capture());
    Status=Result==EBuildStatus::Success?TEXT("Applied to sandbox session"):Describe(Result);
}

void AERH2PlacementSandbox::CancelPreview()
{
    Display(Layout.Capture());
    Status=TEXT("Preview cancelled");
}

void AERH2PlacementSandbox::ResetSandbox()
{
    Layout=ERBuildingLayout::FOccupancy{};
    Display(Layout.Capture());
    Status=TEXT("Sandbox reset");
}
