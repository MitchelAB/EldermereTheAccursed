@echo off
setlocal
set "editor=F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%editor%" (
  echo Unreal Engine 5.9 could not be found at %editor%
  pause
  exit /b 1
)
start "Eldermere Highland Walk" "%editor%" "%~dp0WarlockStory.uproject" /Game/WarlockStory/Dev/Highland/L_HighlandWalk -game -windowed -ResX=1920 -ResY=1080 -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False

