# H2 – Basebuilding: grid and shared edges
Date: 2026-12-19

## Scope and separation
This is an isolated H2 start based on main, not a merge of chatgpt/h1-safe-update.
H1 remains with the local Codex development workflow. Preserve existing world, assets,
save data, newer local C++ and the local foundation placement prototype mentioned in
the project documentation. No Blueprint logic or purchased assets are introduced.

## Implemented
- Pure C++17 horizontal foundation grid: 300 cm cells, 80 cm circular snap tolerance
  (initial values matching the documented local prototype).
- Finite-input and cell bounds checks; output values are unchanged on failure.
- Canonical shared wall edge keys to allow future wall/door/window occupancy checks
  without duplicate edges on adjacent foundations.
- Basic ground-level wall support predicate (either neighboring cell has a foundation).

## Verification
- Standalone C++17 test compiled with GCC, -Wall -Wextra -Werror -pedantic.
- PASS: 14,884 shared-edge cases plus snapping, boundaries and support tests.
- Unreal Automation test source added, not yet compiled/run in Unreal 5.8.
- No new visible geometry, interactive placement, mesh, save integration, inventory
  processing, world edits, or PIE verification in this change.

## Next steps
1. Compare this isolated logic against the newer local ERFoundation and ERCharacter
   changes before merging; do not overwrite local work or duplicate actors.
2. Connect real 3D foundation preview and validated placement to the existing code,
   validating reach, ground traces, blocking collision, resources and overlap.
3. Introduce canonical occupancy and supported walls, then door/window frames and roofs.
4. Save/load, full structural support, removal and resource accounting; verify in UE
   5.8 with existing H1 regression tests, then obtain visual playtest acceptance.

No change to main, H1 branch, maps, existing project files or assets in this commit.

## Round 2 – ground-floor occupancy
- Added ERBuildingOccupancy.h, Tests/ERBuildingOccupancyTests.cpp and Tools/H2OccupancyTests.cpp.
- Foundation cells and canonical edge slots now have independent occupancy.
- Walls, door frames and window frames share an edge slot; duplicates are rejected.
- Unsupported edges are rejected; removing a foundation that is the last support of
  any incident edge is refused without mutating occupancy.
- Removal via either side of an edge resolves the same piece.

### Actual test results (standalone GCC, C++17)
- Grid: 14,884 shared-edge cases plus snapping, boundaries and support tests PASS.
- Occupancy: duplicate, unsupported, removal, invalid and boundary cases PASS.
- 6 x 6 m test house: 4 foundations, 6 walls, 1 door frame, 1 window frame PASS.
- 3,844 shared-occupancy and support-removal scenarios PASS.
- Occupancy compiled with -Wall -Wextra -Werror -pedantic -fsanitize=undefined.
- No Unreal build or PIE run. This house is data only, not a rendered or playable house.

### Next
Reconcile the local foundation prototype with this occupancy model before connecting
actors and preview meshes. No changes to H1, existing maps, inventory or save files.


## Round 3 – logical occupancy snapshots (2026-12-20)
- Capture() returns versioned foundation and canonical edge records in deterministic order. Edge part IDs explicitly remain 0/1/2.
- Restore() validates version, duplicated/out-of-range foundations, edge type/axis, canonical grid bounds and structural support before swapping in the candidate. A rejected snapshot leaves the existing layout unchanged. Handles lower and upper world-grid boundaries.
- Added Tools/H2SnapshotTests.cpp and Tests/ERBuildingSnapshotTests.cpp. Standalone GCC C++17 with -Wall -Wextra -Werror -pedantic -fsanitize=undefined: all three H2 suites PASS (14,884 grid cases, 3,844 occupancy scenarios, house roundtrip, ordering, replacement, nine invalid snapshots, sixteen boundary edges, empty restore).
- This is an in-memory data contract, not disk serialization; it does not save heights, transforms, inventory, materials, roof pieces, or actor IDs. No Unreal build or PIE performed; no maps or assets changed.
- Next: obtain current local ERFoundation and ERCharacter source from Codex before runtime integration. Map snapshot records to a versioned Unreal SaveGame in an isolated test slot with measured Z, asset ID and world identity; verify actual actor reconstruction, costs, collision, and no loss of existing local work.
