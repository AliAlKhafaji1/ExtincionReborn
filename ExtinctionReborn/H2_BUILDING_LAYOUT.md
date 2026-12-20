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


## Round 4 – native visual prototype (2026-12-20)
- Local ERFoundation/ERCharacter integration remains blocked: none of the four GitHub branches contains ERFoundation source. No duplicate foundation gameplay actor or input binding was added.
- ERBuildingGeometry.h converts validated logical snapshots to deterministic centimeter-sized boxes at uniform foundation top Z=0. Foundation 300×300×30 cm, wall height 250 cm, thickness 15 cm, door opening 100×210 cm, window opening 120×100 cm starting 90 cm above foundation. These dimensions are provisional design choices. Canonical edges align between adjacent cells, including minimum boundaries.
- AERH2StructurePreview is a native C++ actor that, when deliberately placed in an isolated editor test level, generates 17 instanced Engine BasicShapes cubes for the 6×6 m demo (4 foundations, 6 solid walls, door and window frames). No automatic spawn, collision, nav influence, gameplay visibility, input, inventory, saves or existing world changes. No Blueprint logic or purchased assets. Roof absent; uniform elevation and overlapping wall corners are prototype limitations.
- Standalone GCC C++17 (-Wall -Wextra -Werror -pedantic -fsanitize=undefined): all four H2 suites PASS. New geometry test confirms 17 boxes, clear openings, wall dimensions, 100 orientation/boundary cases, invalid snapshot preservation, empty restore. Tools/H2GeometryTests.cpp optionally exports the same boxes as OBJ (Z-up centimeters) for external visualization. New UE Automation test source added but not compiled or run in Unreal.
- Next: use current local ERFoundation and ERCharacter source from Codex, then compile in separate UE 5.8 Development copy, place AERH2StructurePreview only in a test level, inspect openings and bounds, and reconcile with actual placement/collision/terrain Z and inventory before changing runtime or the main map.


## Round 5 – flat roof tiles (2026-12-20)
- Single-storey roof occupancy per 300×300 cm cell. An abstract game rule requires a foundation and at least two incident wall/frame edges; door/window frames count, and neighboring roofs never substitute for wall support. Reject duplicate/unsupported roofs and protect removal of the supporting foundation and both sides of shared walls while needed. Remove roof first. This rule is deliberately not real-world structural physics; multi-storey, beams, slope and spans are future work.
- Snapshot version 2 adds sorted roof cells. Version 1 with no roof data is accepted and upgraded on capture; invalid/duplicated/unsupported roofs or a version 1 containing roofs are rejected transactionally. No real save files are touched.
- Geometry uses 20 cm thick flat roof panels at Z=250–270 cm; native preview has bShowRoof toggle, default true, and generates 21 boxes (4 foundation, 13 wall/frame boxes, 4 roof boxes). Existing roofless 17-box demo remains available. Uniform elevation and corner overlap remain visual prototype limitations. No auto-spawn, collision, interactive placement, materials or world changes.
- Standalone GCC C++17 with -Wall -Wextra -Werror -pedantic -fsanitize=undefined: all five suites PASS. Roof tests check 48 support masks including map boundaries, removal scenarios, shared wall support, v1 migration, four corrupt roof snapshot cases with rollback, and exact four roof geometry boxes. Existing grid, occupancy, snapshot and geometry tests pass. Optional OBJ export of roofed demo; Unreal Automation test source added but not compiled or run in UE 5.8.
- Next: actual local ERFoundation and ERCharacter source still absent on GitHub in the branch check. Compare before integrating. In separate UE 5.8 Development copy verify native preview, then connect gameplay placement, costs, terrain/collision and SaveGame in isolated test level/slot. No main, H1, map, assets, local editor or existing save changes.


## Round 6 – targeted placement and editor sandbox (2026-12-20)
- ERBuildingPlacement.h adds typed place/remove requests, finite 3D source/target checks, 520 cm reach for both cursor target and snapped anchor, 80 cm spherical snap tolerance, canonical wall midpoint selection (Z=125 cm), foundation center (Z=0), roof center (Z=250), and revalidation on confirmation. Source and target are local grid coordinates. These are provisional, uniform-height rules matching earlier test values, not actual player traces.
- Preview works on a copy: rejected requests leave both live layout and previous valid output untouched. Confirm resolves current request again. Occupied slots, unsupported roof/wall, wrong piece type on removal and dependent support are rejected. No resources are consumed and no terrain/obstacle/actor-collision check is implemented here.
- AERH2PlacementSandbox is an opt-in editor-only C++ actor, not a second player/foundation implementation. In a separate test level place the actor at the grid origin with unit scale. Choose Part, bRemove, SourceLocalCm, TargetLocalCm in Details. PreviewChange shows the proposed full layout, ConfirmChange commits data to session, CancelPreview restores live geometry, ResetSandbox clears it. Status explains failures. Session data is not reflected/persisted and may reset on editor reconstruction; no world save/undo integration. Never place in the main map. No gameplay keybindings, auto-spawn, collisions, nav or inventory integration.
- Standalone GCC C++17 (-Wall -Wextra -Werror -pedantic -fsanitize=undefined): all six suites PASS. New test constructs the full 6×6 m roofed demo using 16 successful validated requests (4 foundations, 8 edges, 4 roofs, 21 geometry boxes), preview isolation, stale preview duplicate rejection, range and invalid input, typed removal and 100 boundary/orientation cases. Unreal automation test source added, not compiled/run in UE 5.8.
- Next: local ERFoundation and ERCharacter source still unavailable on the unchanged other branches. Obtain it from Codex before runtime integration; compile sandbox in separate Development copy, run editor test, then connect traces, terrain, collision, inventory transaction, actual actor spawn, SaveGame test slot and player input. Main, H1, assets, local editor and actual saves untouched.


## Round 7 – paid placement and environment validation (2026-12-20)
- ERBuildingTransaction.h adds provisional Wood costs: foundation 8 (existing prototype), wall 5, door/window frames 6 each, flat roof 6. The 6×6 m test house costs 98 Wood. Removal currently has no refund; resource recovery is deferred to avoid duplication until proper pickup capacity/ownership support.
- Preview prepares a separate validated candidate; commit repeats placement, requires current matching part/anchor evidence and explicit clearance, checks nine foundation footprint measurements (140 cm from center to edges/corners, expected ground Z=-30 cm, tolerance ±15 cm and max variation 20 cm), then checks available Wood. These are fixed-height prototype rules, not terrain tracing. Missing, invalid, blocked, unsupported or unaffordable placement cannot debit wood or change occupancy. Payment callback must be all-or-nothing. Commit moves a prepared candidate only after successful debit; it does not spawn actors. Removal bypasses placement evidence and has zero debit/refund.
- AERH2PlacementSandbox now shows a simulated Wood budget (default 100, reset applies StartingWood) and simulated clearance/hit/height flags; preview never spends, confirm revalidates, no real world or inventory mutations. ERH2InventoryBridge is an optional uncalled native game-thread adapter using existing UERInventoryComponent Wood count and RemoveItem, with inventory/hotbar rollback on debit failure, intended for isolated future integration only. Not safe to wire into player gameplay before actor and world checks join the transaction. No existing H1 files changed.
- Standalone GCC C++17 (-Wall -Wextra -Werror -pedantic -fsanitize=undefined): all seven suites PASS. New transaction tests cover ten rejection conditions, unchanged preview balance, failed payment, duplicate, removal without refund, protected support and exact 98-Wood house with 16 charges. UE transaction and bridge Automation sources added but not compiled or run in Unreal.
- Next: actual world trace adapter must gather ground and clearance evidence freshly on game thread and validate staged actor spawning/rollback. Obtain current local ERFoundation and ERCharacter source before runtime integration; compile in separate UE 5.8 Development copy and test inventory bridge/placement in isolated level. No map, H1, main, local editor, real save or purchased asset changes.


## Round 8 – native world query adapter (2026-12-20)
- ERBuildingWorldQueries.h builds a pure query plan for the requested piece only: nine vertical ground traces from local Z=30 to -90 for foundations, and inset clearance boxes matching solid pieces of walls, frames, foundation and roof. The 1 cm face inset tolerates touching geometry. Foundation clearance omits the bottom 15 cm allowed contact band to avoid rejecting acceptable ground; obstacles entirely within that band can escape detection. This is a fixed-height prototype, not a fully general terrain-fitting system.
- ERH2WorldQueryBridge.h/.cpp supplies actual Unreal API source for game-thread LineTraceSingleByObjectType (WorldStatic with upward-facing normal) and OverlapAnyTestByObjectType (WorldStatic, WorldDynamic, Pawn, PhysicsBody, Vehicle, Destructible). Grid transform must be unit scale and yaw-only. The query ignores only the preview actor; no collision settings or actors are changed. Static props may qualify as ground, and query-only objects can obstruct; ground filtering, custom object channels, physical support and neighboring built-actor filtering must be refined for production.
- AERH2PlacementSandbox now has bUseWorldChecks (false by default). Enable only on an isolated test level, set actor origin 30 cm above a flat floor and use unit scale. Preview and Confirm gather fresh evidence, with the simulated Wood budget still separate from real inventory. Sandbox has no physical collision and no runtime player binding. No actual Unreal editor run in this environment.
- Standalone GCC C++17 (-Wall -Wextra -Werror -pedantic -fsanitize=undefined): all eight suites PASS. New tests confirm nine trace endpoints, clearance contact-band math, holes in door/window, roof, failure preserving previous output and 36 wall orientation/boundary cases. Added Unreal Automation source checking query plan and null-world rejection, not executed here. Live traces/overlaps remain unverified until UE build and test in Development.
- Next: pass the updated H2 source to Codex in separate Development copy for UE 5.8 compile, test on flat/test-blocked/steep ground with bUseWorldChecks, obtain latest local ERFoundation and ERCharacter source before runtime integration, then stage placement actors with rollback and save test slot. No H1, main, world, assets, local editor or actual save changes.


## Round 9 – staged physical structure runtime (2026-12-20)
- ERBuildingStaging.h prepares and validates the whole logical candidate before stage, debits wood only after stage succeeds, commits logical state and publishes already prepared geometry. Discard called after stage failure or failed debit; previous layout/geometry is retained. The non-failing Publish and all-or-nothing Debit contracts must be validated in Unreal; physical engine activation has not been tested.
- ERH2PhysicalStructure is a transient native actor using Engine BasicShapes cube ISM, initially hidden/no collision, staged from the validated snapshot. Publishes QueryAndPhysics blocking geometry, no overlap events/nav influence. ERH2BuildRuntime is an opt-in standalone PIE/test-level native actor, fixed grid from BeginPlay, accepts explicit local requests and inventory on same world, guards reentry and non-standalone use. Queries ignore only its own prior structure; stage spawns a hidden replacement of all geometry, debit uses existing inventory bridge, publish swaps actors and destroys old. On stage/payment failure staging actor is deactivated/destroyed; EndPlay cleans current actor. No autonomous spawning, player bindings, level edits, save persistence or network support. Rebuilding the whole actor is O(number of pieces), intended only for small test structures. Direct actual collision, mesh material, engine lifecycle, destruction and publish behavior are unverified. Default surfaces remain cubes; wall corners overlap as previously noted.
- ERH2InventoryBridge exposes the existing Wood debit logic separately (no H1 source modifications). ERBuildingTransaction adds WorldStageRejected status; no costs were changed. Standalone GCC C++17 (-Wall -Wextra -Werror -pedantic -fsanitize=undefined) all nine H2 suites PASS. New test verifies invalid placement invokes no callbacks, partial staging cleanup, payment failure with no live change, exact stage/debit/publish order, duplicate prevention, removal failure and removal without refund. Unreal Automation source added but not compiled or run.
- Next: compile in isolated Windows UE 5.8 Development copy with Codex, run H2 automation, create separate flat test level with runtime actor, use an explicit C++ test harness to call TryApply with valid inventory and local source/target, confirm floor/wall collision and rollback in PIE. Obtain current local foundation source before integrating input, terrain, collision, saves or synchronization. No changes to H1, main, saved maps/assets or real saves.

## 20 December 2026 – isolated H2 round 10
- Added ERBuildingAim and ERBuildingRestore: camera-ray projection onto selected anchor plane; bounded snapshot validation and foundation/edge/roof ordered restore with fresh evidence and no partial logical publication. Standalone GCC C++17 (-Wall -Wextra -Werror -pedantic) all ten H2 test suites PASS, including a 16-piece restore, blocked restore rollback, invalid rays, v1 migration and oversize rejection.
- Added ERH2TestDriver: opt-in native local-player test input only on standalone ER_H2Test_* maps, numpad 1-5 select foundation/wall/door frame/window frame/roof, 6 place, 7 remove, 8 save and 9 load. A 0.1s read-only preview draws green/red clearance boxes using current evidence and inventory. No input binding in main world or H1 files; no gameplay UI. Camera projection does not check line-of-sight occlusion. 
- Added ERH2TestSave and runtime methods: explicit opt-in, dedicated ER_H2_Isolated_ slot prefix and validated slot ID, same map short name and fixed grid, max 512 pieces after deserialization, versioned record validation, fresh world checks and physical staging before logical replacement. Isolated layout-only test saves intentionally do not restore or reconcile Wood/inventory; do not use for production gameplay. The 512 limit is not a hardened file parser. Native automation record test source added but not compiled or run.
- Next: in isolated Windows UE 5.8 Development copy, build with UHT and run H2 automation; compare current local ERFoundation and H1 inputs before integrating. Create a separate flat ER_H2Test_* map, place runtime and assigned test driver, enable test input and optional test saves, use disposable inventory and unique slot. Verify green/red aiming, inventory-open behavior, collision and support with a 6 x 6 m structure, wood cost and rejected actions, save/remove/load with exact layout, blocked-load preservation, wrong-map/grid rejection and no real slot changes. Ensure main-level input remains inactive. UE build, PIE, actual input, debug rendering, collision and disk save/load remain unverified. Next production work requires camera occlusion, actual construction meshes, conflict-free input/UI, save and inventory transaction design, terrain integration and local foundation reconciliation. No main, H1, map, asset or real-save modification.

## 20 December 2026 – isolated H2 round 11
- Added ERBuildingDoors: canonical closed-door state, default open frames, 98 x 208 x 8 cm test panel, obstruction-gated closing and validated state pruning. Native test runtime stages closed panels with existing geometry, preserves state when other pieces change, and uses fresh overlap checks before closing or restoring panels. Numpad 0 toggles selected doorway; this is a disappearing/reappearing test panel, not animated hinged art. Test save has an optional closed-door record array; old saves have all doors open. Duplicate/missing/non-door records rejected before publication. Layout-only saves still intentionally do not restore or spend inventory.
- Added visibility trace from camera to snapped anchor, ignoring only the possessing pawn and accepting impact within 15 cm of the anchor. Visibility collision configuration still requires actual UE verification. Test driver suppresses rejected aiming/preview targets. Runtime and preview now enforce the existing 512-piece test-save limit, and preview rejects missing live structure.
- Added ERBuildingSettlement: deterministic adjacent-foundation island groups, floor area, roof coverage, exterior missing-edge and entrance counts; decimal key displays a summary on the isolated test map. A complete exterior frame is not weather sealing; no ownership, NPCs or settlement gameplay is implied.
- Added ERBuildingUpgrades: pure canonical per-piece Wood -> Stone -> Metal progression, tentative cost tables and all-or-nothing payment callback, invalid/missing/max-tier rejection, removal pruning. No actual Unreal item mapping, material or persistence integration yet; not accessible via input. Do not count this as a playable upgrade feature.
- All twelve standalone C++17 suites PASS with -Wall -Wextra -Werror -pedantic -fsanitize=undefined; Tools/RunH2Tests.sh reproduces them from repository root. Native SaveGame automation assertions extended, not compiled/run in Unreal.
- Next: use isolated Windows UE 5.8 Development copy, reconcile unpublished ERFoundation/ERCharacter and current H1 updates, build UHT/C++, run H2 + H1 automation and make disposable ER_H2Test_* map. Check numpad controls and visibility across walls, door closes only when doorway clear, collision/opening and save/restart, legacy/malformed save cases, settlement count and 512-piece cap. Connect actual material/cost IDs and upgrade save records; add production-grade meshes, windows/doors, stairs and remaining master-list construction types, real storage, integrated inventory/world persistence, UX, settlement gameplay and acceptance testing. No main, H1, map, asset or real-save edits. Full H2 not complete.

## 20 December 2026 – isolated H2 round 12
- Connected per-piece Wood -> Stone -> Metal upgrades to existing H1 item IDs (verified in ERCraftingComponent.cpp and ERCharacter.cpp). Prepare/stage/debit/publish is transactional; failed staging or payment leaves tier and physical state unchanged. Native runtime uses three instanced mesh components, configurable optional Wood/Stone/Metal materials, same cube geometry/collision; if materials unset tiers share default appearance. No assets imported. Numpad + upgrades selected existing piece; cost is provisional (2x Wood base for Stone, 3x for Metal). Tier records preserved when other pieces change, pruned upon removal and stored in separate isolated save records. No production durability or damage balancing.
- Added fence and gate-frame edges to the same canonical grid/occupancy, 150 cm height, 150 cm gate opening, toggleable test gate panel and shared placement, costs, queries, upgrades, settlement analysis and persistence. Fence 4 Wood, gate frame 6 Wood. Low perimeter edges do not support roofs; removing a fence does not remove roof support. Numpad - selects fence, * selects gate, 0 toggles selected door/gate; gate panel unanimated. Snap anchor remains common wall midpoint for simplicity. Occupancy snapshot v3 supports new enum values, accepts legacy v1/v2, rejects new edge types in old-version records. Closed gate save record must match actual gate kind. Settlement exterior completeness excludes low perimeter edges, entrance count includes gates.
- Tightened actual runtime placement, preview, door/gate toggle and upgrades to standalone ER_H2Test_* maps; save rejects unexpectedly missing physical actor. Qualified known FBox name ambiguity in native wrappers/tests. All fourteen standalone C++17 suites PASS with warnings as errors and UBSan, including tier-stage rollback and exact unchanged geometry, fence/gate roof and save migration cases. UE inventory and save-record automation source extended but not compiled or run.
- Next: use isolated Windows UE 5.8 Development copy, run UHT/C++ and H1/H2 automation, create disposable test map and verify actual inventory transactions, material appearance, fence/gate physics, input and save/restart, per H2_ACCEPTANCE.md. Continue with playable stairs/multi-level floors, bridges and other construction, production storage/inventory save coordination, UI, assets, settlements and complete acceptance. Existing local ERFoundation and H1 updates still need reconciliation before production integration. Main/H1/world/assets untouched.
