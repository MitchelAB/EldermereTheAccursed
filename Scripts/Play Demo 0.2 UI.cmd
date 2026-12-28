@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Play02.ps1" -InterfaceBuild %*
if errorlevel 1 pause
