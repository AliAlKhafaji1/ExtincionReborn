#pragma once

#include "CoreMinimal.h"
#include "ERBuildingWorldQueries.h"

class AActor;
class UWorld;

namespace ERH2WorldQueryBridge
{
    // Native Unreal queries only. No actor mutation or inventory debit.
    // The grid must use unit scale with a yaw-only orientation.
    // IgnoreActor is the editor preview or its own committed structure, never a generic ignore list.
    ERBuildingLayout::FBuildEvidence GatherPlacementEvidence(
        UWorld* World,const FTransform& GridToWorld,
        const ERBuildingLayout::FBuildRequest& Request,const AActor* IgnoreActor);
}
