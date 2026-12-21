# H2 acceptance and local handoff

This is an isolated source branch. Do not copy binaries into a running editor or change ER_MainWorld. Do not close Unreal without permission. Compare local ERFoundation, ERCharacter and H1 development changes before any merge. Build and test in the separate Development copy with UE 5.8. No acquired assets or external cost.

## Test evidence

- Standalone: from repository root run `bash Tools/RunH2Tests.sh` (GCC or compatible CXX). All 32 suites passed on 21 December 2026 (C++17, strict warnings, UBSan).
- Unreal Editor development build: pending; no installed Unreal toolchain in the cloud environment.
- Unreal Automation: pending; run group `ExtinctionReborn.H2` and existing H1 regression suites after successful build. Do not classify standalone tests as Unreal playtests.
- Real rendering, interaction, collision, disk persistence and performance: pending.

## Disposable local map

1. Create a separate flat level with a name beginning `ER_H2Test_`. Never use the main world. Use a disposable player inventory and unique isolated slot. Do not overwrite any existing map.
2. Place AERH2BuildRuntime at a suitable grid origin (unit scale, yaw only, local Z=0 at foundation top; terrain top approximately 30 cm below). Place AERH2TestDriver, assign runtime and explicitly enable test input. Optionally assign three approved existing materials for Wood, Stone and Metal. Leave unset if none approved. Enable isolated test saves only with a unique slot ID (alphanumerics/underscore).
3. In standalone PIE or a standalone game with correct pawn and existing inventory component, use numpad 1-5 to choose foundation, wall, door frame, window frame, roof. Minus fence; multiply gate. 6 place, 7 remove, 0 toggle selected door/gate, plus upgrade, decimal settlement overview; 8/9 isolated layout save/load.
4. Verify actual placement, exact resource accounting and rejection without debit: obstruction, height mismatch, range, unsupported roof, duplicates, insufficient inventory. Four foundations + six walls + two frames + four roofs cost 98 Wood. A fence costs 4 Wood, gate frame 6. Upgrade a foundation with 16 Stone then 24 Metal; reject further upgrade. Check distinct material visuals if assigned.
5. Check door/gate cannot close on pawn or prop; opening removes only the panel. Verify no roof supported by fence/gate; roof load blocks removal of necessary supports. Check no placing through intervening visibility-blocking geometry, no input route when inventory open, no H2 runtime outside test map.
6. Save, modify, reload and restart: layout, closed doors/gates and upgrades preserved. Block new panel volume before load to verify failure preserves current layout. Reject map/grid mismatch and malformed records; legacy v1/v2 migration. Layout-only reload intentionally does NOT restore inventory; never use for real player progression.
7. Record UE build/test logs, screenshots and issues. Do not publish, merge to main, or overwrite local work until reviewed.

## Historical initial remaining scope (superseded by current release gates below)

- Native test source exists for foundations/floor surface, walls, roofs, frames, fence, gate, snapping, reach, overlap, prototype costs and tier upgrades. Production verification and visual assets pending. Separate elevated floors, stairs and bridges pending.
- Real hinged doors/window gameplay, final materials, meshes, sound and UX pending.
- H1 contains storage-chest functionality; H2 must reconcile placement, ownership, real inventory and world-save transactions. Current isolated layout save is not production.
- Settlement metrics exist, but settlement ownership, infrastructure, furnishings, beds, lighting, power, water, farms, greenhouses, animal enclosures, harbors and gameplay pending. Plan farming overlap with H5.
- Final local build, playtests, performance and integration acceptance pending. Do not mark H2 complete until tested against the roadmap and master list.

## Round 13 furnishing and utility additions
- F2 chest, F3 table, F4 bed; F5 selects Wood/Stone/Metal, F6 deposits five, F7 withdraws five. Numpad divide cycles solar/lamp/water tank/planter; F8 toggles test sunlight. Existing structure-selection keys return to structure mode. Place/remove using numpad 6/7. Verify actual input in standalone, not editor shortcuts.
- Try each furnishing on a free foundation, ensure blocked/unsupported/duplicate placement does not charge Wood. Attempt foundation removal under furniture; must reject. Check chest resource totals across deposits, partial/full withdrawal rejection, distinct chest inventories, nonempty removal refusal, nonempty save/load refusal. Empty all chests before exiting; test stock is volatile. No real inventory/save progression.
- Test v4 isolated save round-trip with empty furniture and legacy v1-v3 migration, malformed/duplicate/unbacked furniture rejection, blocked load preserves prior world. Test actual UE PointLight behavior: two lights per exposed panel, roof or simulated darkness turns them off, disconnected foundation groups remain independent. Water tank capacity and planter counts are only provisional.
- Standalone evidence: sixteen suites PASS. UE build, automation, gameplay, actual real rendering and save I/O still pending. Furniture storage, electricity and water/farming must receive production integration; current test prototypes are not final features.

## Round 14 stair prototype
F9 cycles north/east/south/west. In standalone test build an uncovered foundation adjacent to a supported roof, choose orientation and place. Verify 18 Wood charged only on success, blocked/cost/landing rejection, walking up and down actual 15 steps, roof landing clearance, no removing required landing or covering stair, save/load roundtrip. Seventeen standalone suites PASS; UE traversal and general multi-storey construction pending.

## Round 15 bridge, water and upper level
- F10 cycles bridge alignment. Place only between two available opposite foundation banks; verify 20 Wood, obstruction rejection, rail/deck collision and protection of each support. Confirm connected utility/settlement overview, no entire bridge chain.
- F11 manual test rain pulse: exposed tanks fill, covered tanks do not, connected planters use 10 units per growth step, three steps mature. F12 virtual harvest after selecting and aiming at mature planter. No inventory credit. Verify disconnected planters remain dry; save/load validated water/growth state.
- PageUp upper build mode, PageDown ground. Base roof acts as upper floor; place supported walls/door/window frames and upper roof. Verify exact payment, 270 cm offset, support and stair exit protection, collision/playable stairs, upper save/restart, blocked restore and old-version migration. Upper door actuation/materials/furniture/additional floors not supported.
- Twenty standalone suites passed. Unreal UHT/C++ build, automation, real playtest, visual quality and performance still pending. Test only with disposable inventory and isolated save.

## Round 16 – economy and HUD acceptance (local Unreal required)
- In a disposable standalone ER_H2Test_* map, enable bAllowIsolatedTestSaves, set a unique TestSlotId and opt in to bUseIsolatedEconomy before BeginPlay. Verify starting balances, construction/upgrade payments, chest deposit/withdrawal and that actual H1 items remain unchanged. Reject insufficient funds without mutation.
- Save with stock in a chest, alter stock/wallet/layout, save again; restart and load newest. Verify full wallet and contents, old checkpoint remains available if newest test checkpoint is corrupt, wrong map/grid and blocked world restore leave current state intact. Use only disposable test slots. In normal inventory mode verify old layout-only saves still load and nonempty chest saves reject.
- Check F1 HUD toggle, live cost/level/balance/feedback, keyboard focus and cleanup after ending Play. Run native ERH2 save tests plus all existing H1/H2 automation. 22 portable suites passed; none of these native acceptance checks is yet verified.

## Round 17 – upper door acceptance
In the isolated map, build a supported upper door frame. PageUp, select the frame, aim and press numpad 0. Confirm panel collision blocks passage, reopening permits passage and a pawn in opening prevents closing. Confirm a ground door with same grid key is independent, an unrelated placement preserves state, and removing the upper frame prunes the panel. Save closed, reopen and load; then test blocked restore with a pawn in the panel. Verify v7 wallet/checkpoint migration and v7 upper doors load open. Run extended native save test, no production saves. 23 standalone suites passed; all UE-specific steps remain pending.

## Round 18 – upper material acceptance
Use the isolated map and test wallet. Place an upper door frame, close it, upgrade it with numpad + twice (12 Stone, 18 Metal); verify no extra debit at Metal. Verify frame and panel share material, no duplicate floor, ground and upper tier states independent. Test insufficient balance, removal cleanup, saved v9 tiers after restart, and v8 migration to Wood with closed door intact. Native test added; run it locally alongside all prior acceptance items. 24 portable suites passed. No native build/playtest was performed.

## Round 19 – upper furnishing acceptance
PageUp then F2–F4; place chest/table/bed on supported upper floor, verify cost, ghost/visibility, collision, one per tile, blocked stair landing and roof-floor removal guard. Place same-key chest on ground; deposit/withdraw with F5–F7 independently. Reject deletion of stocked chest; v10 wallet save/restart restores both floors, v9 migrates with no upper furniture, normal mode rejects stocked chests on either floor. Obstructed restore must preserve present state. Run extended native tests locally. 25 standalone suites passed; UE checks pending.

## Round 20 – shelter-zone acceptance
Build roofed rooms in isolated test map; press numpad decimal to see green enclosed tiles/orange exposed tiles and counts. Open an exterior door or replace wall with window and confirm exposed; close door and confirm recomputation. Open/close internal door to merge/split zones, place bed and verify count, repeat on supported upper floor. Confirm derived results after save/load and no resource changes. Run ExtinctionReborn.H2.ShelterZones locally. 26 standalone suites passed; UE rendering/input/playtest pending.

## Round 21 – generator acceptance
Ground utility cycle / selects generator. Place for 18 Wood, aim at it and Home adds one charge for 3 Wood (cap five). Confirm invalid/insufficient transactions do not debit. Place lamps and solar; F8 toggles test sun, End advances one explicit pulse. Verify only needed generators consume charge, empty generator lights go out, isolated groups never share power. Test v11 wallet save/restart, legacy migration and normal-mode charged-generator save/load rejection. No real-time or physical fuel simulation. 27 standalone tests passed; run native save test and playtest locally.

## Round 22 – explicit utility acceptance
In disposable map enable bUseExplicitUtilities before Play. Build adjacent foundations with solar/generator, lamp, tank and planter. Verify disconnected lamp stays dark and planter dry. Select ground wall and aim at shared edge; Insert costs 2 Wood and connects, Delete removes with no refund. Verify duplicate/insufficient requests and linked foundation deletion reject; remove conduit first. Decimal draws cyan links, test F8/End/F11 pulses and restart with v12 isolated link slot. Confirm automatic mode still works with previous slots and legacy formats. 28 standalone suites passed; native save/build/playtest pending.

## Round 23 – test claims acceptance
Enable bUseTestClaims in disposable map; build two separate groups. Claim one with [ as test owner 1, switch with backslash and claim other as owner 2. Verify foreign edits/removal, ground/upper doors, upgrades, chest transfer, generator, harvest and utility edits reject before changes; own and unclaimed operations remain available. Try foreign join and claiming mixed group. Unclaim own group with ]; verify expansion is unclaimed until re-claimed. Decimal marks owner/foreign; v13 isolated slot restores claims, v12 legacy stays disabled. Test identities share one test wallet; this is not multiplayer authorization. Native build/playtest pending; 29 standalone suites passed.

## Round 24 – visual-detail acceptance
In isolated test map enable bShowArchitecturalDetails. Build matching wood/stone/metal structures and inspect board/masonry/rib/floor relief, openings and upper level. Set optional accent materials; disable flag and verify original geometry remains. Test walking, doors/windows, preview, visibility trace, save/load, large candidate performance and fallback. Reproduce geometry preview outside UE with C++ exporter then Blender script; Blender material colors illustrative only. 30 standalone suites passed; all UE-specific checks still open.

## Round 25 – furnishing and link appearance acceptance
Enable bShowArchitecturalDetails, build each furniture type, including upper chest/table/bed, all stair orientations and both bridges. Verify visible accents, no new blockers or visibility hits, unchanged costs and persistence after v13 reload. Explicit mode: create/remove links and inspect paired floor markers in both orientations; the strips denote one shared abstract edge, not separately simulated utilities. Disable details and verify all accents disappear without changing gameplay. Check large candidates for graceful fallback and frame cost. Run ExtinctionReborn.H2.FurnishingDetails and all other native H2 tests after compiling. 31 standalone suites passed; no native checks were executed here.

## Current release gates — 21 December 2026
The isolated prototype is **not a production-ready H2 release**. Historical round sections retain their original dated evidence; use the current 32-suite result and the following checklist for the next local session.

| Master-list H2 item | Current source coverage | Required before release |
| --- | --- | --- |
| Foundations, floors, walls, roofs, openings, fences, gates, snapping, validation | Isolated placement, collision-source, costs, support and save rules | UE build, actual placement/collision/controls, final meshes/materials, dynamic doors and window interactions |
| Stairs, bridges, second storey | Supported two-level test geometry | UE pawn traversal, collision and sightline; generalized floors if required by design |
| Wood, stone, metal, modern buildings and upgrades | Three provisional tiers, visual relief, no modern-building kit | Approved realistic material assets, distinct modern building art/design |
| Storage, furniture, beds, lighting | Test chests and transferable raw stock, decorative table/bed, lamps | Integrate existing H1 storage/item identities; actual sleep/interaction design, final models/UI |
| Electricity, solar, generator, water storage, pipes | Abstract automatic/shared/split networks and manual pulses, visible connection markers | Real gameplay cable/pipe assets, balance and production persistence |
| Farms and greenhouses | Hand-pulsed water/planter growth and harvest test only | Greenhouse/farming gameplay and H5 dependency review |
| Animal enclosures and harbors | Fences and bridge prototype only | Dedicated gameplay/design and asset implementation; do not place animals in ER_MainWorld |
| Settlements | Connected-group and shelter analysis, local test claims | Production ownership/persistence and intended settlement gameplay; no multiplayer claim without network authority |

### Local Codex handoff (Windows, UE 5.8)
1. Read AGENTS.md. Identify the actual original and Development project roots; inventory local uncommitted changes, local ERFoundation and ERCharacter implementations, H1 storage, Config and Content. Fetch the H2 branch; compare its changes with current local files, retaining the user's world and local H1. Use a disposable separate Development worktree/copy and a named backup. Never overwrite maps/World Partition, never copy binaries into a live editor, never close the editor without permission. Do not merge main or H1 from this branch automatically.
2. In the verified UE 5.8 test copy, perform a Development Editor Win64 target build, retaining full UBT/UHT logs. Warn before compiling; if the currently running editor or a dirty session blocks safe build, request permission instead of closing it. Fix first compilation errors in isolated source and rerun until successful. Do not infer native success from 32 portable suites.
3. Run all native tests under ExtinctionReborn.H2 plus the current existing H1 automation groups in the local editor test runner; save report/log, exact group names and real pass/fail counts. Resolve failures and rerun. Record existing baseline warnings separately from new regressions.
4. Create only a disposable ER_H2Test_* map as above, use a unique test slot and test wallet. Run every manual scenario in rounds 12–26. Record before/after inventory, checkpoint reload/restart, screenshots of both storeys, material/lighting variants, input, claims, removals and traversal. Verify feature guards also reject the normal map/gameplay context. Do not save or move any actor in ER_MainWorld.
5. Measure a small house and a representative large candidate: capture frame timing, instance counts, peak staging memory and visual fallback; compare detail-enabled/disabled. Report actual readings and target hardware. Verify no H1 inventory/crafting/controls regression.
6. Correct native failures in the isolated branch; prepare an explicit production integration proposal with world-save semantics, approved assets, remaining master-list gameplay and a reviewable diff. Keep true production merge separate and only after user-approved comparison and verified acceptance. No claim of completion while any required gate is unresolved.

## Round 26 – separate power/water acceptance
In a new disposable ER_H2Test_* map enable bUseExplicitUtilities AND bUseSeparateUtilities before BeginPlay. Use isolated wallet and a unique split test slot. Put solar/generator, lamp, tank and planter on four foundation tiles. Select ground wall and toggle channel with U (HUD shows Link: power/water); Insert/Delete add/remove only selected channel (2 Wood per added channel, no refund). A water-only path must not power lamps; a power-only path must not supply planters. Confirm opposite channel remains intact when one is removed, shared edge can carry both paid links, duplicate/foreign/insufficient requests reject without debit, foundation removal is blocked by either link. Decimal shows yellow power and cyan water; floor detail strips are cosmetic. Check End/F11 pulses, generator charges, roof shading and water use. Save/restart in v14 split slot, confirm links and wallet, then test prior v12/v13 shared slots with separate flag disabled. Rejected malformed/mode-mismatched save must not overwrite live state. Run updated ExtinctionReborn.H2.TestSaveRecord locally. 32 standalone C++17 suites passed; UE5.8 build/playtest/native I/O not executed. Real gameplay pipes/cables/production integration still require completion. All earlier release gates still apply.
