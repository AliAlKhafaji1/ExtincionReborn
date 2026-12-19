#include "ERCrowdManager.h"
#include "Engine/World.h"
#include "NavigationData.h"

void UERCrowdManager::OnNavDataUnregistered(ANavigationData& NavData)
{
    const UWorld* World = NavData.GetWorld();
    if (World && World->bIsTearingDown && GetNavData() == &NavData)
    {
        // Detach delegates and release the crowd without searching a dying world.
        SetNavData(nullptr, false);
        DestroyCrowdManager();
        UE_LOG(LogTemp, Verbose, TEXT("ER Nav: released crowd during teardown"));
        return;
    }
    Super::OnNavDataUnregistered(NavData);
}
