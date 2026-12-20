#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingTierGeometry.h"
#include "ERH2PhysicalStructure.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;

// Transient, single-storey prototype; created only by the opt-in H2 runtime.
// Hidden and non-colliding until the complete candidate has been staged.
UCLASS(NotPlaceable)
class EXTINCTIONREBORN_API AERH2PhysicalStructure : public AActor
{
    GENERATED_BODY()

public:
    AERH2PhysicalStructure();
    bool StageSnapshot(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
        const ERBuildingLayout::FClosedDoors& ClosedDoors={},
        const ERBuildingLayout::FUpgradeState& Upgrades={});
    void ConfigureMaterials(UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal);
    void PublishStaged();
    void Deactivate();

private:
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> Meshes;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> StoneMeshes;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> MetalMeshes;
    bool bReady=false;
};
