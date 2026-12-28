@echo off
setlocal
cd /d "%~dp0.."
set "EXE=%CD%\Saved\ValemereBuild\Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe"
if not exist "%EXE%" (
  echo Build with Scripts\Build.ps1 -Package -Valemere
  pause
  exit /b 1
)
set "QUALITY="
set "PERCENT=75"
if /i "%~1"=="light" (
  set "QUALITY=sg.PostProcessQuality 1,sg.ShadowQuality 1,sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.EffectsQuality 2,sg.AntiAliasingQuality 1,sg.TextureQuality 2,"
  set "PERCENT=58"
)
start "" "%EXE%" /Game/Valemere/L_ValemereStudy -EldermereDemo -UserDir="%CD%\Saved\DemoPlayer" -WindowedFullscreen -ResX=3440 -ResY=1440 -NoSplash -ExecCmds="%QUALITY%r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage %PERCENT%,r.MotionBlurQuality 0,t.MaxFPS 120"
