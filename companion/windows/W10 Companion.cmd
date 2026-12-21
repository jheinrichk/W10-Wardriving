@echo off
rem W10 OUI DETECTION Companion launcher. Keep this file next to W10Companion.ps1.
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -STA -File "%~dp0W10Companion.ps1" %*
if errorlevel 1 (
  echo.
  echo The companion stopped with an error. See the message above.
  pause
)
