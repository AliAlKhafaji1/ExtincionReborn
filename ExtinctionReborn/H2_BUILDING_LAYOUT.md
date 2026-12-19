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
