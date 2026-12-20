#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingPlacement.h"
#include "ERH2PlacementSandbox.generated.h"

class UInstancedStaticMeshComponent;

UENUM()
enum class EERH2SandboxPart : uint8
{
    Foundation = 0, Wall = 1, DoorFrame = 2, WindowFrame = 3, Roof = 4
};

// Optional editor-only, session-local placement experiment. No player bindings,
// auto-spawn, collisions, inventory or changes to the existing game actors.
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

    UPROPERTY(VisibleAnywhere, Transient, Category = "ER|H2")
    FString Status;

    ERBuildingLayout::FOccupancy Layout;
    ERBuildingLayout::FBuildRequest MakeRequest() const;
    void Display(const ERBuildingLayout::FOccupancySnapshot& Snapshot);
};
