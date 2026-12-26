param(
    [string]$EngineRoot = 'F:\EpicGames\UE_5.9',
    [switch]$Listen,
    [string]$Join,
    [ValidateRange(1024, 65535)]
    [int]$Port = 17861
)

$ErrorActionPreference = 'Stop'
if ($Listen -and $Join) { throw 'Choose either -Listen or -Join.' }
$projectRoot = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$project = Join-Path $projectRoot 'WarlockStory.uproject'
$map = '/Game/WarlockStory/Maps/L_ArcaneTestingGrounds'
$destination = if ($Join) { $Join } elseif ($Listen) { "${map}?listen" } else { $map }
$options = @('-game', '-windowed', '-ResX=1920', '-ResY=1080', "-port=$Port",
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
& $editor $project $destination @options
