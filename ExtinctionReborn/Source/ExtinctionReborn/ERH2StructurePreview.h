#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERH2StructurePreview.generated.h"

class UInstancedStaticMeshComponent;

// Opt-in visual test actor, no automatic spawning or integration with player input.
// Place only in an isolated test level. Hidden in gameplay, no collision or navigation.
UCLASS()
class EXTINCTIONREBORN_API AERH2StructurePreview : public AActor
{
    GENERATED_BODY()

public:
    AERH2StructurePreview();
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "ER|H2")
    TObjectPtr<UInstancedStaticMeshComponent> PreviewMeshes;

    UPROPERTY(EditAnywhere, Category = "ER|H2")
    bool bShowDemoHouse = true;

    UPROPERTY(EditAnywhere, Category = "ER|H2")
    bool bShowRoof = true;
};
