#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingStaging.h"
#include "ERBuildingSettlement.h"
#include "ERBuildingUpgrades.h"
#include "ERBuildingFurnishings.h"
#include "ERBuildingUtilities.h"
#include "ERBuildingShelter.h"
#include "ERBuildingPens.h"
#include "ERBuildingClaims.h"
#include "ERBuildingTestWallet.h"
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
    ERBuildingLayout::FUpgradeOutcome TryUpgrade(const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory,bool bUpper=false);
    FTransform GetUpperGrid() const;
    ERBuildingLayout::FBuildOutcome TryUpperApply(const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory);
    ERBuildingLayout::FBuildOutcome PreviewUpperApply(const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory) const;
    bool HasIsolatedEconomy() const { return bEconomyActive; }
    int32 GetBuildResource(ERBuildingLayout::EStoredResource Resource,UERInventoryComponent* Inventory) const;
    bool AdvanceTestWater(bool bRain,ERBuildingLayout::FWaterStep& Out);
    bool AdvanceTestPower(ERBuildingLayout::FPowerStep& Out);
    ERBuildingLayout::EGeneratorStatus ChargeTestGenerator(const ERBuildingLayout::FFurnishRequest& Request,UERInventoryComponent* Inventory);
    bool HarvestTestPlanter(const ERBuildingLayout::FFurnishRequest& Request);
    bool ToggleTestSunlight();
    bool GetUtilityGroups(std::vector<ERBuildingLayout::FUtilityGroup>& Out) const;
    const ERBuildingLayout::FUtilityNetwork& GetUtilityNetwork() const {return UtilityNetwork;}
    ERBuildingLayout::EUtilityLinkStatus TryUtilityLink(const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory,
        ERBuildingLayout::EUtilityChannel Channel=ERBuildingLayout::EUtilityChannel::Power);
    bool OwnsStructure(const AActor* Actor) const;
    ERBuildingLayout::FFurnishOutcome PreviewFurnish(const ERBuildingLayout::FFurnishRequest& Request,UERInventoryComponent* Inventory,bool bUpper=false) const;
    ERBuildingLayout::FFurnishOutcome TryFurnish(const ERBuildingLayout::FFurnishRequest& Request,UERInventoryComponent* Inventory,bool bUpper=false);
    ERBuildingLayout::EStorageStatus TryStorage(const ERBuildingLayout::FFurnishRequest& Request,ERBuildingLayout::EStoredResource Resource,int Amount,bool Deposit,UERInventoryComponent* Inventory,bool bUpper=false);
    int32 GetChestStock(const ERBuildingLayout::FFurnishRequest& Request,ERBuildingLayout::EStoredResource Resource,bool bUpper=false) const;
    bool TryToggleDoor(const ERBuildingLayout::FBuildRequest& Request,bool bUpper=false);
    bool GetSettlementGroups(std::vector<ERBuildingLayout::FSettlementGroup>& Out) const;
    bool GetShelterZones(std::vector<ERBuildingLayout::FShelterZone>& Out) const;
    int32 GetDockCount() const;
    bool GetAnimalPens(std::vector<ERBuildingLayout::FAnimalPen>& Out) const;
    const ERBuildingLayout::FClaims& GetClaims() const {return Claims;}
    int32 GetTestOwner() const {return TestOwner;}
    bool CycleTestOwner();
    bool TrySettlementClaim(const ERBuildingLayout::FBuildRequest& Request,bool bRelease);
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
    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> GreenhouseCoverMaterial;

    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    bool bShowArchitecturalDetails=true;
    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> WoodDetailMaterial;
    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> StoneDetailMaterial;
    UPROPERTY(EditAnywhere, Category="ER|H2|Prototype materials")
    TObjectPtr<UMaterialInterface> MetalDetailMaterial;

    AERH2PhysicalStructure* StageCandidate(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
        const ERBuildingLayout::FClosedDoors& Doors,const ERBuildingLayout::FUpgradeState& Tiers,
        const ERBuildingLayout::FFurnishings& FurnitureState,bool bSunlight,const ERBuildingLayout::FUpperStorey& UpperState,
        const ERBuildingLayout::FUtilityNetwork* NetworkOverride=nullptr);
    void PublishCandidate(AERH2PhysicalStructure* Staged);
    UPROPERTY(EditAnywhere, Category="ER|H2|Isolated economy")
    bool bUseIsolatedEconomy=false;
    UPROPERTY(EditAnywhere, Category="ER|H2|Isolated economy")
    FIntVector StartingTestResources=FIntVector(2000,1000,1000);
    UPROPERTY(EditAnywhere, Category="ER|H2|Utilities")
    bool bUseExplicitUtilities=false;
    UPROPERTY(EditAnywhere, Category="ER|H2|Utilities")
    bool bUseSeparateUtilities=false;
    ERBuildingLayout::FUtilityNetwork UtilityNetwork;
    UPROPERTY(EditAnywhere, Category="ER|H2|Claims")
    bool bUseTestClaims=false;
    ERBuildingLayout::FClaims Claims;
    // Explicit editor-authored local grid cells, not water simulation. Frozen at BeginPlay.
    UPROPERTY(EditAnywhere, Category="ER|H2|Dock test")
    bool bEnableTestDockWater=false;
    UPROPERTY(EditAnywhere, Category="ER|H2|Dock test")
    TArray<FIntPoint> TestDockWaterTiles;
    ERBuildingLayout::FDockWaterCells DockWater;
    int32 TestOwner=1;
    bool bEconomyActive=false;
    ERBuildingLayout::FTestWallet Wallet;
    bool DebitBuildResource(ERBuildingLayout::EStoredResource Resource,int Amount,UERInventoryComponent* Inventory);
    FString GetIsolatedSlotName() const;
    ERBuildingLayout::FOccupancy Layout;
    ERBuildingLayout::FClosedDoors ClosedDoors;
    ERBuildingLayout::FUpgradeState Upgrades;
    ERBuildingLayout::FFurnishings Furniture;
    ERBuildingLayout::FUpperStorey Upper;
    FTransform FixedGrid=FTransform::Identity;
    bool bApplying=false;
    bool bTestSunlight=true;
};
