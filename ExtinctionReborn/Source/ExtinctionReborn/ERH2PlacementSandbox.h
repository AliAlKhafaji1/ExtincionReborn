#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingTransaction.h"
#include "ERH2PlacementSandbox.generated.h"

class UInstancedStaticMeshComponent;

UENUM()
enum class EERH2SandboxPart : uint8
{
    Foundation = 0, Wall = 1, DoorFrame = 2, WindowFrame = 3, Roof = 4, Fence = 5, GateFrame = 6
};

// Optional editor-only, session-local placement experiment. No player bindings,
// auto-spawn, physical building collision, real inventory or existing actor edits.
UCLASS()
class EXTINCTIONREBORN_API AERH2PlacementSandbox : public AActor
{
    GENERATED_BODY()

public:
    AERH2PlacementSandbox();
    virtual void OnConstruction(const FTransform& Transform) override;

    UFUNCTION(CallInEditor, Category = "ER|H2")
    void PreviewChange();

    UFUNCTION(CallInEditor, Category = "ER|H2")
    void ConfirmChange();

    UFUNCTION(CallInEditor, Category = "ER|H2")
    void CancelPreview();

    UFUNCTION(CallInEditor, Category = "ER|H2")
    void ResetSandbox();

private:
    UPROPERTY(VisibleAnywhere, Category = "ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> Meshes;

    UPROPERTY(EditAnywhere, Category = "ER|H2")
    EERH2SandboxPart Part = EERH2SandboxPart::Foundation;

    UPROPERTY(EditAnywhere, Category = "ER|H2")
    bool bRemove = false;

    UPROPERTY(EditAnywhere, Category = "ER|H2")
    FVector SourceLocalCm = FVector(0,0,160);

    UPROPERTY(EditAnywhere, Category = "ER|H2")
    FVector TargetLocalCm = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, Category = "ER|H2|World checks")
    bool bUseWorldChecks = false;

    UPROPERTY(EditAnywhere, Category = "ER|H2|Simulated checks")
    bool bSimulatedClearance = true;

    UPROPERTY(EditAnywhere, Category = "ER|H2|Simulated checks")
    bool bSimulatedGroundHit = true;

    UPROPERTY(EditAnywhere, Category = "ER|H2|Simulated checks")
    double SimulatedGroundHeightCm = -30.0;

    UPROPERTY(EditAnywhere, Category = "ER|H2|Simulated budget", meta = (ClampMin = "0"))
    int32 StartingWood = 100;

    UPROPERTY(VisibleAnywhere, Transient, Category = "ER|H2|Simulated budget")
    int32 WoodRemaining = 100;

    UPROPERTY(VisibleAnywhere, Transient, Category = "ER|H2")
    FString Status;

    ERBuildingLayout::FOccupancy Layout;
    ERBuildingLayout::FBuildRequest MakeRequest() const;
    ERBuildingLayout::FBuildEvidence MakeEvidence(const ERBuildingLayout::FBuildRequest& Request) const;
    void Display(const ERBuildingLayout::FOccupancySnapshot& Snapshot);
};
