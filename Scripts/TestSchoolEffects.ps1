# Standalone art and campaign checks. Independent profiles preserve demo saves.
param(
    [string]$Engine = 'F:/EpicGames/UE_5.9',
    [string[]]$Cases = @('Schools','UnboundVoid','CrimsonSovereign','WitheredKing','FirstPerson')
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$failures = @()
foreach ($case in $Cases) {
    $label = 'School' + $case + 'Review'
    $extra = @()
    if ($case -in 'Schools','FirstPerson') {
        $map = '/Game/WarlockStory/Dev/VisualBenchmark/L_VisualBenchmark'
        $test = "WarlockStory.VisualBenchmark.$case"
        if ($case -eq 'Schools') { $extra += '-WarlockSchoolReview' }
    } elseif ($case -in 'UnboundVoid','CrimsonSovereign','WitheredKing') {
        $map = '/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout'
        $test = 'WarlockStory.Demo.Spells'
        $extra += "-DemoEntity=$case"
    } else {
        throw "Unknown case $case"
    }
    $log = "$root/Saved/Logs/$label.log"
    $session = @(
        "$root/WarlockStory.uproject", $map, '-game','-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080',
        '-Unattended','-NoSound','-NoSplash','-DDC=NoShared','-WarlockChapterRehearsal','-WarlockPresentationShots',
        '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
        "-WarlockCampaignTestRun=$([guid]::NewGuid())",
        "-ExecCmds=DisableAllScreenMessages,r.ScreenPercentage 100,r.VSync 0,Automation RunTests $test",
        '-TestExit=Automation Test Queue Empty', "-ReportExportPath=$root/Saved/Automation/$label","-abslog=$log"
    ) + $extra
    & $editor @session | Out-Null
    $exitCode = $LASTEXITCODE
    $summary = Select-String -Path $log -SimpleMatch 'Test Completed. Result={Success}'
    $errors = Select-String -Path $log -Pattern 'Failed to compile Material|LogAutomationController: Error|Fatal error:'
    $shots = @(Select-String -Path $log -SimpleMatch 'Tracing Screenshot').Count
    $expected = @{Schools=19; FirstPerson=1; UnboundVoid=3; CrimsonSovereign=2; WitheredKing=3}
    if ($exitCode -ne 0 -or !$summary -or $errors -or $shots -ne $expected[$case]) {
        $failures += $case
    }
    Write-Output "$case exit $exitCode, $shots captures. See $log"
}
if ($failures.Count) { throw "Inspect failed cases $failures" }
