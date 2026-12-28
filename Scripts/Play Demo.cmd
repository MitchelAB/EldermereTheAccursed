@echo off
setlocal
cd /d "%~dp0.."
set "EXE=%CD%\Saved\ValemereBuild\Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe"
if not exist "%EXE%" (
  echo Build with Scripts\Build.ps1 -Package -Valemere
  pause
  exit /b 1
)
start "" "%EXE%" /Game/Valemere/L_ValemereStudy -EldermereDemo -UserDir="%CD%\Saved\DemoPlayer" -WindowedFullscreen -ResX=3440 -ResY=1440 -NoSplash -ExecCmds="r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage 75,r.MotionBlurQuality 0,t.MaxFPS 120"
