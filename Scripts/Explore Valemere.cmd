@echo off
setlocal
cd /d "%~dp0.."
set "EXE=%CD%\Saved\BriarhavenBuild\Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe"
if not exist "%EXE%" set "EXE=%CD%\Saved\ValemereBuild\Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe"
if not exist "%EXE%" (
  echo Run Scripts\Build.ps1 -Package -Valemere first.
  pause
  exit /b 1
)
set "SCALE=100"
if "%~1"=="75" set "SCALE=75"
start "" "%EXE%" /Game/Valemere/L_ValemereStudy -UserDir="%CD%\Saved\ValePlay" -WindowedFullscreen -ResX=3440 -ResY=1440 -NoSplash -ExecCmds="r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage %SCALE%,r.MotionBlurQuality 0,t.MaxFPS 120"
