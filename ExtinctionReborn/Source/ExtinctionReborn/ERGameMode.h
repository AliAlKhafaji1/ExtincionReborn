#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ERGameMode.generated.h"

UCLASS()
class EXTINCTIONREBORN_API AERGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:

    AERGameMode();
#if !UE_BUILD_SHIPPING
    void StartWildlifePreview();
private:
    FTimerHandle PreviewTimer;
    int32 PreviewAttempts = 0;
    int32 PreviewCount = 0;
    void TrySpawnPreview();
#endif

protected:

    virtual void BeginPlay() override;
};
