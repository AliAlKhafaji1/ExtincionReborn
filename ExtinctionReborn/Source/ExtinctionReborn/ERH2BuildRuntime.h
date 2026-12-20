#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingStaging.h"
#include "ERBuildingSettlement.h"
#include "ERBuildingUpgrades.h"
#include "ERBuildingFurnishings.h"
#include "ERBuildingUtilities.h"
#include "ERH2BuildRuntime.generated.h"

class AERH2PhysicalStructure;
class UERInventoryComponent;
class UMaterialInterface;

// Explicit opt-in standalone PIE/test-level actor. No autonomous building or
// player bindings. Grid captured at BeginPlay; isolated test saves only.
UCLASS()
class EXTINCTIONREBORN_API AERH2BuildRuntime : public AActor
{
    GENERATED_BODY()

public:
    AERH2BuildRuntime();
    ERBuildingLayout::FBuildOutcome TryApply(
        const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory);

    ERBuildingLayout::FBuildOutcome PreviewApply(
        const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory) const;

    const FTransform& GetFixedGrid() const { return FixedGrid; }
    ERBuildingLayout::FUpgradeOutcome TryUpgrade(const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory);
    bool ToggleTestSunlight();
    bool GetUtilityGroups(std::vector<ERBuildingLayout::FUtilityGroup>& Out) const;
    bool OwnsStructure(const AActor* Actor) const;
    ERBuildingLayout::FFurnishOutcome PreviewFurnish(const ERBuildingLayout::FFurnishRequest& Request,UERInventoryComponent* Inventory) const;
    ERBuildingLayout::FFurnishOutcome TryFurnish(const ERBuildingLayout::FFurnishRequest& Request,UERInventoryComponent* Inventory);
    ERBuildingLayout::EStorageStatus TryStorage(const ERBuildingLayout::FFurnishRequest& Request,ERBuildingLayout::EStoredResource Resource,int Amount,bool Deposit,UERInventoryComponent* Inventory);
    int32 GetChestStock(const ERBuildingLayout::FFurnishRequest& Request,ERBuildingLayout::EStoredResource Resource) const;
    bool TryToggleDoor(const ERBuildingLayout::FBuildRequest& Request);
    bool GetSettlementGroups(std::vector<ERBuildingLayout::FSettlementGroup>& Out) const;
    bool SaveIsolatedTest();
    bool LoadIsolatedTest();

    ERBuildingLayout::FOccupancySnapshot CaptureLayout() const { return Layout.Capture(); }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<AERH2PhysicalStructure> CurrentStructure;

    UPROPERTY(EditAnywhere, Category="ER|H2|Isolated save")
    bool bAllowIsolatedTestSaves=false;

    UPROPERTY(EditAnywhere, Category="ER|H2|Isolated save")
    FString TestSlotId;

    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> WoodMaterial;
    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> StoneMaterial;
    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> MetalMaterial;

    AERH2PhysicalStructure* StageCandidate(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
        const ERBuildingLayout::FClosedDoors& Doors,const ERBuildingLayout::FUpgradeState& Tiers,
        const ERBuildingLayout::FFurnishings& FurnitureState,bool bSunlight);
    void PublishCandidate(AERH2PhysicalStructure* Staged);
    FString GetIsolatedSlotName() const;
    ERBuildingLayout::FOccupancy Layout;
    ERBuildingLayout::FClosedDoors ClosedDoors;
    ERBuildingLayout::FUpgradeState Upgrades;
    ERBuildingLayout::FFurnishings Furniture;
    FTransform FixedGrid=FTransform::Identity;
    bool bApplying=false;
    bool bTestSunlight=true;
};
