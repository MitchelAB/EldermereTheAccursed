param(
    [string]$EngineRoot = 'F:\EpicGames\UE_5.9',
    [ValidateRange(1024, 65535)]
    [int]$Port = 17861,
    [switch]$Headless,
    [switch]$CombatFixture,
    [switch]$BurstFixture,
    [switch]$ArcaneFixture,
    [switch]$GravityFixture,
    [switch]$SummonFixture,
    [switch]$SpellbookFixture,
    [switch]$CombatManaFixture,
    [switch]$CorruptionFixture,
    [switch]$ConduitFixture
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $projectRoot 'WarlockStory.uproject'
$runId = Get-Date -Format 'yyyyMMdd-HHmmss-ffff'
$runRoot = Join-Path $projectRoot ('Saved\Automation\ListenSmoke-' + $runId)
New-Item -ItemType Directory -Path $runRoot | Out-Null
$hostLog = Join-Path $runRoot 'Host.log'
$clientLog = Join-Path $runRoot 'Client.log'
$hostReport = Join-Path $runRoot 'HostReport'
$graphics = if ($Headless) { @('-NullRHI') } else { @('-RenderOffscreen', '-ResX=800', '-ResY=450', '-windowed') }
$common = @(
    "`"$project`"", '-game', '-Unattended', '-NoSound', '-NoSplash', '-DDC=NoShared',
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
) + $graphics
if ($SummonFixture) {
    $common += '"-LogCmds=LogPracticeSummon Verbose"'
}
$fixture = if ($ConduitFixture) { 'WarlockStory.ConduitNetwork' } elseif ($CorruptionFixture) { 'WarlockStory.Corruption' } elseif ($CombatManaFixture) { 'WarlockStory.CombatMana' } elseif ($SpellbookFixture) { 'WarlockStory.ArenaSpellbook' } elseif ($SummonFixture) { 'WarlockStory.SummonFixture' } elseif ($GravityFixture) { 'WarlockStory.GravityFixture' } elseif ($ArcaneFixture) { 'WarlockStory.ArcaneFixture' } elseif ($BurstFixture) { 'WarlockStory.BurstFixture' } elseif ($CombatFixture) { 'WarlockStory.CombatFixture' }
$map = if ($ArcaneFixture -or $GravityFixture -or $SummonFixture -or $SpellbookFixture -or $CombatManaFixture -or $CorruptionFixture -or $ConduitFixture) { '/Game/WarlockStory/Maps/L_ArcaneTestingGrounds' } else { '/Game/WarlockStory/Maps/L_MovementGym' }
$hostFilter = if ($fixture) { "$fixture.Host" } else { 'WarlockStory.ListenHost' }
$clientFilter = if ($fixture) { "$fixture.Client" } else { 'WarlockStory.ListenServer' }

$listen = $null
$client = $null
try {
    $listen = Start-Process -FilePath $editor -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru -ArgumentList (
        $common + "${map}?listen" +
        "-port=$Port" + '-multihome=127.0.0.1' + "-abslog=`"$hostLog`"" +
        "-ExecCmds=`"Automation RunTests $hostFilter`"" +
        "-ReportExportPath=`"$hostReport`"" + '-LogCmds="LogWarlockStorySpell Verbose"'
    )
    $ready = $false
    for ($attempt = 0; $attempt -lt 60 -and !$listen.HasExited; $attempt++) {
        if ((Test-Path -LiteralPath $hostLog) -and
            (Select-String -LiteralPath $hostLog -Pattern "GameNetDriver.*listening on port $Port\b" -Quiet) -and
            (Select-String -LiteralPath $hostLog -Pattern 'Took .*LoadMap' -Quiet)) {
            $ready = $true
            break
        }
        Start-Sleep -Seconds 1
    }
    if (!$ready) {
        throw "Listen server did not become ready. See $hostLog"
    }

    $client = Start-Process -FilePath $editor -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru -ArgumentList (
        $common + "127.0.0.1:$Port" + "-abslog=`"$clientLog`"" +
        "-ExecCmds=`"Automation RunTests $clientFilter`"" +
        "-ini:Input:[/Script/EnhancedInput.EnhancedInputDeveloperSettings]:InputSettingsSaveSlotName=WarlockStoryTest_$runId" +
        '-TestExit="Automation Test Queue Empty"' + "-ReportExportPath=`"$runRoot`""
    )
    for ($attempt = 0; $attempt -lt 90 -and !$client.HasExited -and !$listen.HasExited; $attempt++) {
        $null = $client.WaitForExit(1000)
    }
    if ($listen.HasExited -or !$client.HasExited -or $client.ExitCode -ne 0) {
        throw "Listen-client test did not exit cleanly. See $hostLog and $clientLog"
    }

    $report = Get-Content -LiteralPath (Join-Path $runRoot 'index.json') -Raw | ConvertFrom-Json
    $expected = @(
        'WarlockStory.ListenServer.ClientInteractionAndResources',
        'WarlockStory.ListenServer.PlayerDodgeAndBindings',
        'WarlockStory.ListenServer.Spellcasting',
        'WarlockStory.ListenServer.SprintAndPlaceholder'
    )
    $expectedClient = if ($fixture) { @($clientFilter) } else { $expected }
    foreach ($name in $expectedClient) {
        $test = $report.tests | Where-Object fullTestPath -eq $name
        if ($test.state -ne 'Success') {
            throw "$name did not pass. See $runRoot"
        }
        Write-Output "PASS: $name"
    }

    $hostIndex = Join-Path $hostReport 'index.json'
    for ($attempt = 0; $attempt -lt 10 -and !$listen.HasExited -and !(Test-Path -LiteralPath $hostIndex); $attempt++) {
        Start-Sleep -Seconds 1
    }
    $hostTests = Get-Content -LiteralPath $hostIndex -Raw | ConvertFrom-Json
    $expectedHost = if ($fixture) { @($hostFilter) } else { @('WarlockStory.ListenHost.Spellcasting', 'WarlockStory.ListenHost.SprintAndPlaceholder') }
    foreach ($name in $expectedHost) {
        $hostTest = $hostTests.tests | Where-Object fullTestPath -eq $name
        if ($hostTest.state -ne 'Success') {
            throw "$name did not pass. See $hostLog and $hostReport"
        }
        Write-Output "PASS: $name"
    }
    Write-Output "Report and logs: $runRoot"
}
finally {
    foreach ($process in @($client, $listen)) {
        if ($process -and !$process.HasExited) {
            Stop-Process -InputObject $process
        }
    }
}
