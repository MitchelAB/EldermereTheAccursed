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
start "Eldermere: The Accursed" "%editor%" "%~dp0WarlockStory.uproject" /Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening -game -windowed -ResX=1920 -ResY=1080 -WarlockCampaignTestRun=ed237d30-09f8-42b9-a342-18ad5dd5698d -WarlockChapterRehearsal -WarlockAwakening -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False
