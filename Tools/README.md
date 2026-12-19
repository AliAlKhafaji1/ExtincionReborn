# H1 GitHub update procedure

This branch is based on the uploaded main-project snapshot, not the newer local Development copy from 19 December. Do not copy entire Source or Content folders over newer work.

1. In GitHub Desktop, fetch and select the proposed update branch and pull if necessary.
2. Save your work and close Unreal yourself.
3. In the GitHub checkout root, double-click UpdateAndPlay.bat. Choose the real Development project folder (with Content and ExtinctionReborn.uproject), and the installed UE 5.8 folder.
4. Review the files and type BUILD. The script compares the listed local C++ files with the original Git blob hashes (also accepts LF/CRLF variants) before any copy. It backs up the files that change to Saved/Backups/GitHubUpdate-... and then compiles. It opens Unreal only if the editor build succeeds. It does not merge or delete local files, overwrite maps or saves, import content, or run automation tests.
5. Press Play in Unreal. Run the existing ExtinctionReborn.Inventory.Gathering automation test and manually check repairs with a portable station, a nearby deployed station, and a distant deployed station. The expected cost is one stone or metal with an available station, otherwise two; fiber cost stays one.
6. If local source has changed, stop and supply the newer source for reconciliation. Do not force-copy over it. If compilation fails, preserve the error log and the source backup. The user can restore the two backed-up files if needed.
7. For future updates, maintain the manifest per release with each changed file's correct previous and incoming blob hashes. Download the next revision through GitHub Desktop first.

Windows PowerShell and Unreal compilation have not been tested in this chat environment. If the script is blocked by your computer's execution policy, use the manual workflow rather than bypassing that policy. No changes to the main branch or actual Unreal installation are made by this branch itself.

## Build and Check (GitHub checkout only)

After fetching/pulling the test branch in GitHub Desktop, save and close Unreal yourself. Double-click `BuildAndCheck.bat` in the repository root. This is a separate CMD workflow for the actual GitHub checkout, not a way to copy or synchronize the original Unreal project. It uses the confirmed default UE 5.8 installation path and requires the local Content folder. It does not change PowerShell execution policy, kill processes or download files.

Each run writes a fresh local folder in `ExtinctionReborn/Saved/ERChecks/` with AssetAudit.txt, Build.log, Automation.log and the Unreal automation JSON/HTML report if produced. It builds the Editor target and requests the ExtinctionReborn automation suite with UnrealEditor-Cmd and NullRHI. Success is reported only if the process exits successfully, a fresh JSON report and the successful completion log exist, and all 11 currently expected test paths have success entries. Inspect the complete report for extra tests and warnings. Missing assets are reported as expected files, not proof of asset validity. No personal saves are used by the enumerated project tests, and the script starts no PIE session. It does not verify graphics or modify maps. Source: Epic [Run Automation Tests](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine) and [Review Test Results](https://dev.epicgames.com/documentation/unreal-engine/review-test-results-in-unreal-engine). The script is statically checked but not yet run on Windows/UE 5.8 in this environment.
