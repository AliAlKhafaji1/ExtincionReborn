#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingStaging.h"
#include "ERBuildingSettlement.h"
#include "ERH2BuildRuntime.generated.h"

class AERH2PhysicalStructure;
class UERInventoryComponent;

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

    FString GetIsolatedSlotName() const;
    ERBuildingLayout::FOccupancy Layout;
    ERBuildingLayout::FClosedDoors ClosedDoors;
    FTransform FixedGrid=FTransform::Identity;
    bool bApplying=false;
};
