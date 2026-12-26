param(
    [string]$EngineRoot = 'F:\EpicGames\UE_5.9'
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$project = Join-Path $projectRoot 'WarlockStory.uproject'
$options = @('-game', '-windowed', '-ResX=1280', '-ResY=720',
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
& $editor $project '/Game/WarlockStory/Maps/L_CampaignSetup' @options
