#pragma once

#include "ERBuildingTransaction.h"
#include "ERBuildingUpgrades.h"
#include "ERBuildingFurnishings.h"

class UERInventoryComponent;

namespace ERH2InventoryBridge
{
    // All-or-nothing debit of existing Wood stacks on the game thread.
    bool TryDebitWood(UERInventoryComponent* Inventory,int Amount);
    bool TryTransferStorage(UERInventoryComponent* Inventory,ERBuildingLayout::EStoredResource Resource,int Amount,bool Deposit);
    bool TryDebitUpgrade(UERInventoryComponent* Inventory,ERBuildingLayout::EBuildTier Resource,int Amount);

    // Optional game-thread adapter for the existing H1 inventory API. Only commits
    // logical occupancy and wood; do not invoke from actual player placement until
    // world trace generation and actor spawning are in the same transaction.
    ERBuildingLayout::FBuildOutcome TryCommitLogicalBuild(
        ERBuildingLayout::FOccupancy& Layout,
        const ERBuildingLayout::FBuildRequest& Request,
        const ERBuildingLayout::FBuildEvidence& FreshEvidence,
        UERInventoryComponent* Inventory);
}
