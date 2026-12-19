@echo off
powershell.exe -NoProfile -File "%~dp0Tools\UpdateAndPlay.ps1"
set "ER_EXIT=%ERRORLEVEL%"
if not "%ER_EXIT%"=="0" echo Update stopped or failed. Review the message above.
pause
exit /b %ER_EXIT%
