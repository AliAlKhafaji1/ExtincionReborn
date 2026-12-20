#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingStaging.h"
#include "ERH2BuildRuntime.generated.h"

class AERH2PhysicalStructure;
class UERInventoryComponent;

// Explicit opt-in standalone PIE/test-level actor. No autonomous building or
// player bindings. Grid captured at BeginPlay; no save or replication support.
UCLASS()
class EXTINCTIONREBORN_API AERH2BuildRuntime : public AActor
{
    GENERATED_BODY()

public:
    AERH2BuildRuntime();
    ERBuildingLayout::FBuildOutcome TryApply(
        const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory);

    ERBuildingLayout::FOccupancySnapshot CaptureLayout() const { return Layout.Capture(); }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<AERH2PhysicalStructure> CurrentStructure;

    ERBuildingLayout::FOccupancy Layout;
    FTransform FixedGrid=FTransform::Identity;
    bool bApplying=false;
};
