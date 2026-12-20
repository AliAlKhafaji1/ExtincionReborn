#include "ERH2PlacementSandbox.h"
#include "ERH2WorldQueryBridge.h"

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

    const TCHAR* DescribeOutcome(const ERBuildingLayout::FBuildOutcome& Result)
    {
        using S=ERBuildingLayout::ETransactionStatus;
        switch(Result.Status)
        {
        case S::Success: return TEXT("Valid");
        case S::PlacementRejected: return Describe(Result.Placement);
        case S::MissingEvidence: return TEXT("Placement evidence missing");
        case S::Obstructed: return TEXT("Placement obstructed");
        case S::InvalidGround: return TEXT("Terrain unsuitable");
        case S::InsufficientWood: return TEXT("Insufficient simulated wood");
        default: return TEXT("Payment rejected");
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
    Status=bUseWorldChecks?TEXT("World queries enabled; simulated Wood budget."):
        TEXT("Simulated checks and budget only; Preview or Confirm.");
}

ERBuildingLayout::FBuildRequest AERH2PlacementSandbox::MakeRequest() const
{
    using namespace ERBuildingLayout;
    return {static_cast<EBuildPart>(Part),bRemove?EBuildAction::Remove:EBuildAction::Place,
            {SourceLocalCm.X,SourceLocalCm.Y,SourceLocalCm.Z},
            {TargetLocalCm.X,TargetLocalCm.Y,TargetLocalCm.Z}};
}

ERBuildingLayout::FBuildEvidence AERH2PlacementSandbox::MakeEvidence(
    const ERBuildingLayout::FBuildRequest& Request) const
{
    using namespace ERBuildingLayout;
    if(bUseWorldChecks) return ERH2WorldQueryBridge::GatherPlacementEvidence(GetWorld(),GetActorTransform(),Request,this);
    FBuildEvidence Evidence;
    FResolvedPlacement Resolved;
    if (ResolvePlacement(Request,Resolved)!=EBuildStatus::Success) return Evidence;
    Evidence.HasAnchor=true;
    Evidence.Part=Request.Part;
    Evidence.Anchor=Resolved.Anchor;
    Evidence.Clearance=bSimulatedClearance?EClearance::Clear:EClearance::Blocked;
    Evidence.Ground.fill({bSimulatedGroundHit,SimulatedGroundHeightCm});
    return Evidence;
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
    const auto Request=MakeRequest();
    const auto Result=PreviewPaidBuild(Layout,Request,WoodRemaining,MakeEvidence(Request),Proposed);
    if(Result.Status==ETransactionStatus::Success)
    {
        Display(Proposed);
        Status=FString::Printf(TEXT("Preview only; cost %d simulated Wood"),Result.RequiredWood);
    }
    else
    {
        Display(Layout.Capture());
        Status=DescribeOutcome(Result);
    }
}

void AERH2PlacementSandbox::ConfirmChange()
{
    using namespace ERBuildingLayout;
    const auto Request=MakeRequest();
    const auto Result=CommitPaidBuild(Layout,Request,WoodRemaining,MakeEvidence(Request),
        [this](int Amount)
        {
            if (Amount>WoodRemaining) return false;
            WoodRemaining-=Amount;
            return true;
        });
    Display(Layout.Capture());
    Status=Result.Status==ETransactionStatus::Success?
        FString::Printf(TEXT("Applied; %d simulated Wood remaining"),WoodRemaining):FString(DescribeOutcome(Result));
}

void AERH2PlacementSandbox::CancelPreview()
{
    Display(Layout.Capture());
    Status=TEXT("Preview cancelled");
}

void AERH2PlacementSandbox::ResetSandbox()
{
    Layout=ERBuildingLayout::FOccupancy{};
    WoodRemaining=FMath::Max(0,StartingWood);
    Display(Layout.Capture());
    Status=TEXT("Sandbox reset");
}
