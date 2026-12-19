@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Extinction Reborn - Build and Check
set "PROJECT_DIR=%~dp0ExtinctionReborn"
set "PROJECT=%PROJECT_DIR%\ExtinctionReborn.uproject"
set "ENGINE=C:\Program Files\Epic Games\UE_5.8"
set "BUILDER=%ENGINE%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%ENGINE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if not exist "%~dp0.git" goto :badproject
if not exist "%PROJECT%" goto :badproject
if not exist "%PROJECT_DIR%\Content\" goto :badproject
if not exist "%BUILDER%" goto :badengine
if not exist "%EDITOR%" goto :badengine
if not exist "%PROJECT_DIR%\Saved\ERChecks\" mkdir "%PROJECT_DIR%\Saved\ERChecks"
if not exist "%PROJECT_DIR%\Saved\ERChecks\" goto :badreport

:unique
set "REPORT=%PROJECT_DIR%\Saved\ERChecks\Run-%RANDOM%-%RANDOM%"
if exist "%REPORT%\" goto :unique
mkdir "%REPORT%"
if errorlevel 1 goto :badreport
echo Report folder: "%REPORT%"
echo This builds ONLY the GitHub project beside this script.
echo No automatic editor closing, source copying, pull, asset import or save deletion.

call :CheckClosed UnrealEditor.exe
if errorlevel 1 goto :editoropen
call :CheckClosed UnrealEditor-Cmd.exe
if errorlevel 1 goto :editoropen

set "EQUIPMENT=%PROJECT_DIR%\Content\ExtinctionReborn\Equipment"
(
echo Extinction Reborn H1 expected package files
echo PRESENT means file exists, NOT that mesh, materials, skeleton or animation are valid.
echo.
echo Required character, tools and stations:
for %%A in (SK_Survivor SK_Arms SM_StoneAxe SM_StonePickaxe SM_MetalAxe SM_MetalPickaxe SM_Shovel SM_FishingRod SM_BuildingHammer SM_Flashlight SM_Binoculars SM_Workbench SM_Furnace SM_CookStation SM_Campfire SM_RepairStation SM_StorageChest) do call :Asset %%A
echo.
echo Expected wearable meshes:
for %%A in (SK_WovenPack SK_ExpeditionPack SK_TrailBoots SK_WoolHat SK_Shirt SK_WinterCoat SK_Raincoat SK_Trousers SK_Gloves SK_DiveMask SK_DiveTank) do call :Asset %%A
echo.
echo Expected movement clips:
for %%P in (A_TP A_FP) do for %%M in (Idle Walk Run CrouchIdle CrouchWalk Jump Fall Float Swim) do call :Asset %%P_%%M
echo.
echo Optional modular appearance:
for %%P in (Hair Beard Brows) do for %%N in (01 02 03 04 05 06 07 08) do call :OptionalAsset SK_%%P_%%N
) > "%REPORT%\AssetAudit.txt"
type "%REPORT%\AssetAudit.txt"
echo.
echo Compiling C++ ... Full compiler output goes into Build.log.
call "%BUILDER%" ExtinctionRebornEditor Win64 Development -Project="%PROJECT%" -WaitMutex > "%REPORT%\Build.log" 2>&1
if errorlevel 1 goto :buildfailed
echo BUILD SUCCEEDED
findstr /L /C:"Result:" "%REPORT%\Build.log"

call :CheckClosed UnrealEditor.exe
if errorlevel 1 goto :editoropen
call :CheckClosed UnrealEditor-Cmd.exe
if errorlevel 1 goto :editoropen

echo.
echo Running project automation tests without rendering.
echo This may take several minutes. No automatic Play-in-Editor session is started.
"%EDITOR%" "%PROJECT%" -unattended -nop4 -nosplash -NullRHI -NoSound -ExecCmds="Automation RunTest ExtinctionReborn;Quit" -ReportExportPath="%REPORT%\Automation" -abslog="%REPORT%\Automation.log" > "%REPORT%\AutomationConsole.log" 2>&1
set "TEST_EXIT=%ERRORLEVEL%"
if not "%TEST_EXIT%"=="0" goto :testfailed
if not exist "%REPORT%\Automation\index.json" goto :testunverified
if not exist "%REPORT%\Automation.log" goto :testunverified
findstr /L /C:"TEST COMPLETE. EXIT CODE: 0" "%REPORT%\Automation.log" >nul
if errorlevel 1 goto :testunverified
for %%T in (ExtinctionReborn.Inventory.ChapterOne ExtinctionReborn.Inventory.Processing ExtinctionReborn.Inventory.Field ExtinctionReborn.Inventory.ChestWorld ExtinctionReborn.Inventory.Gathering ExtinctionReborn.Inventory.Equipment ExtinctionReborn.World.ProfilesAndCare ExtinctionReborn.Player.Save ExtinctionReborn.H1.SurvivorMotion ExtinctionReborn.H1.AppearanceChoices ExtinctionReborn.H1.InspectionFit) do (
    call :CheckTest %%T
    if errorlevel 1 goto :testunverified
)
echo BUILD AND EXPECTED AUTOMATION TESTS SUCCEEDED.
echo Review the report for any additional tests and warnings.
echo Visual playtests and missing models are NOT verified.
echo Report folder: "%REPORT%"
pause
exit /b 0

:Asset
if exist "%EQUIPMENT%\%~1.uasset" (echo PRESENT %~1) else (echo MISSING %~1)
exit /b 0

:OptionalAsset
if exist "%EQUIPMENT%\%~1.uasset" echo PRESENT %~1
exit /b 0

:CheckClosed
tasklist /FI "IMAGENAME eq %~1" /NH > "%REPORT%\EditorCheck-%~1.txt" 2>&1
if errorlevel 1 exit /b 1
findstr /I /L /C:"%~1" "%REPORT%\EditorCheck-%~1.txt" >nul
if errorlevel 2 exit /b 1
if not errorlevel 1 exit /b 1
exit /b 0

:CheckTest
findstr /L /C:"Test Completed. Result={Success}" "%REPORT%\Automation.log" | findstr /L /C:"Path={%~1}" >nul
if errorlevel 1 (
    echo Not confirmed: %~1
    exit /b 1
)
echo PASS %~1
exit /b 0

:badproject
echo GitHub project or local Content folder is missing. Nothing built.
goto :failed
:badengine
echo Unreal Engine 5.8 not found at "%ENGINE%". Nothing built.
goto :failed
:badreport
echo Cannot make a local report folder. Nothing built.
goto :failed
:editoropen
echo Editor is running or could not verify process status. Save and close it yourself before retrying.
goto :failedreport
:buildfailed
echo BUILD FAILED. Details:
type "%REPORT%\Build.log"
goto :failedreport
:testfailed
echo AUTOMATION FAILED OR EDITOR EXITED WITH ERROR %TEST_EXIT%. Inspect the logs.
goto :failedreport
:testunverified
echo AUTOMATION RESULTS NOT FULLY CONFIRMED. Inspect Automation.log and the JSON report.
goto :failedreport
:failedreport
echo Report folder: "%REPORT%"
:failed
pause
exit /b 1
