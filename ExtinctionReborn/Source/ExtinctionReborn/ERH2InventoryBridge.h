#pragma once

#include "ERBuildingTransaction.h"

class UERInventoryComponent;

namespace ERH2InventoryBridge
{
    // Optional game-thread adapter for the existing H1 inventory API. Only commits
    // logical occupancy and wood; do not invoke from actual player placement until
    // world trace generation and actor spawning are in the same transaction.
    ERBuildingLayout::FBuildOutcome TryCommitLogicalBuild(
        ERBuildingLayout::FOccupancy& Layout,
        const ERBuildingLayout::FBuildRequest& Request,
        const ERBuildingLayout::FBuildEvidence& FreshEvidence,
        UERInventoryComponent* Inventory);
}
