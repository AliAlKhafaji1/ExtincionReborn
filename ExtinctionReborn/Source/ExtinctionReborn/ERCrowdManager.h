#pragma once

#include "CoreMinimal.h"
#include "Navigation/CrowdManager.h"
#include "ERCrowdManager.generated.h"

UCLASS()
class EXTINCTIONREBORN_API UERCrowdManager : public UCrowdManager
{
    GENERATED_BODY()

public:
    virtual void OnNavDataUnregistered(ANavigationData& NavData) override;
};
