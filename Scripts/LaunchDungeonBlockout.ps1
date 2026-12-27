param(
    [string]$EngineRoot = 'F:\EpicGames\UE_5.9',
    [Guid]$Profile = [Guid]::NewGuid(),
    [switch]$FromOpening
)

$ErrorActionPreference = 'Stop'
$project = Join-Path (Split-Path -Parent $PSScriptRoot) 'WarlockStory.uproject'
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
Write-Output "Isolated dungeon profile $Profile"
$destination = if ($FromOpening) {
    '/Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening'
} else {
    '/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout'
}
$options = @($destination, '-game', '-windowed', '-ResX=1920', '-ResY=1080', "-WarlockCampaignTestRun=$Profile",
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
if ($FromOpening) {
    $options += '-WarlockChapterRehearsal'
}
& $editor $project @options
