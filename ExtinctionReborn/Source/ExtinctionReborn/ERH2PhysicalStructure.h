#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingTierGeometry.h"
#include "ERBuildingFurnishings.h"
#include "ERBuildingUtilities.h"
#include "ERBuildingUpperStorey.h"
#include "ERH2PhysicalStructure.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;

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
        const ERBuildingLayout::FUpgradeState& Upgrades={},
        const ERBuildingLayout::FFurnishings& Furniture={},bool bSunlight=true,
        const ERBuildingLayout::FUpperStorey& Upper={},const ERBuildingLayout::FUtilityNetwork& Network={});
    void ConfigureMaterials(UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal,UMaterialInterface* GreenhouseCover=nullptr);
    void ConfigureVisualDetails(bool bEnabled,UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal);
    void PublishStaged();
    void Deactivate();

private:
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> Meshes;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> StoneMeshes;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> MetalMeshes;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> GreenhouseCovers;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> WoodDetails;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> StoneDetails;
    UPROPERTY(VisibleAnywhere, Category="ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> MetalDetails;
    bool bVisualDetails=true;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPointLightComponent>> UtilityLights;
    bool bReady=false;
};
