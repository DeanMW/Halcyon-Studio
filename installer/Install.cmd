@echo off
if not exist "%~dp0install.ps1" (
  echo Extract the whole zip file first, then run Install again.
  pause
  exit /b 1
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
pause
