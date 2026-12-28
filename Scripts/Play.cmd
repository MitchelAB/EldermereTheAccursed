@echo off
setlocal
cd /d "%~dp0.."
set "STAGE=StagedBuilds"
if exist "Saved\ActiveBuild.txt" (
  findstr /x "ActionBuild" "Saved\ActiveBuild.txt" >nul && set "STAGE=ActionBuild"
)
set "EXE=%CD%\Saved\%STAGE%\Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe"
if not exist "%EXE%" (
  echo Build first with Scripts\Build.ps1 -Package
  pause
  exit /b 1
)
set "SCALE=100"
if "%~1"=="75" set "SCALE=75"
start "" "%EXE%" -UserDir="%CD%\Saved\SoloRange" -WindowedFullscreen -ResX=3440 -ResY=1440 -NoSplash -ExecCmds="r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage %SCALE%,r.MotionBlurQuality 0,t.MaxFPS 120"
