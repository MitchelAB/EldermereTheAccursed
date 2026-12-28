@echo off
setlocal
set "editor=F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%editor%" (
  echo Unreal Engine 5.9 could not be found at %editor%
  pause
  exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-WarlockStory.dll" (
  echo The local Eldermere editor build is missing.
  pause
  exit /b 1
)
set "profile="
for /f %%G in ('powershell.exe -NoProfile -NonInteractive -Command "[guid]::NewGuid().ToString()"') do set "profile=%%G"
if not defined profile (
  echo Could not create a fresh campaign profile.
  exit /b 1
)
if /i "%~1"=="--check-profile" (
  echo %profile%
  exit /b 0
)
start "Eldermere: The Accursed" "%editor%" "%~dp0WarlockStory.uproject" /Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening -game -WarlockCampaignTestRun=%profile% -WarlockChapterRehearsal -WarlockAwakening -WarlockVillages -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False
