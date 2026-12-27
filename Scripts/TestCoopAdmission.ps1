param(
    [string]$EngineRoot = 'F:\EpicGames\UE_5.9',
    [ValidateRange(1024, 65534)]
    [int]$Port = 17878
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$map = '/Game/WarlockStory/Dev/CoopAdmission/L_CoopAdmissionFixture'
$output = Join-Path $root ('Saved\Automation\CoopAdmissionNetwork-' + (Get-Date -Format 'yyyyMMdd-HHmmss-ffff'))
New-Item -ItemType Directory -Path $output | Out-Null
$common = @(('"' + (Join-Path $root 'WarlockStory.uproject') + '"'), '-game', '-NullRHI', '-Unattended',
    '-NoSound', '-NoSplash', '-DDC=NoShared', '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
$processes = [System.Collections.Generic.List[System.Diagnostics.Process]]::new()

function Start-FixtureProcess([string[]]$Options) {
    $process = Start-Process -FilePath $editor -WorkingDirectory $root -WindowStyle Hidden -PassThru -ArgumentList ($common + $Options)
    $processes.Add($process)
    return $process
}

function Wait-FixtureResult([string]$Path, [scriptblock]$Check, [System.Diagnostics.Process]$Process, [int]$Seconds = 65) {
    $deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
    do {
        if ((Test-Path -LiteralPath $Path) -and (& $Check $Path)) { return }
        if ($Process.HasExited) { throw "Process exited before the expected result. See $Path" }
        Start-Sleep -Milliseconds 500
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "Timed out waiting for fixture evidence in $Path"
}

function Start-FixtureHost([string]$Profile, [int]$GamePort, [switch]$Verify) {
    $log = Join-Path $output "Host-$Profile.log"
    $options = @("${map}?listen?HostProfile=$Profile", "-port=$GamePort", '-multihome=127.0.0.1', "-abslog=`"$log`"")
    if ($Verify) {
        $report = Join-Path $output 'HostReport'
        $options += @('-ExecCmds="Automation RunTests WarlockStory.CoopAdmission.Host"', "-ReportExportPath=`"$report`"")
    }
    $process = Start-FixtureProcess $options
    Wait-FixtureResult $log { param($file) (Select-String -LiteralPath $file -SimpleMatch "Admitted fixture $Profile as local player" -Quiet) -and
        (Select-String -LiteralPath $file -Pattern "GameNetDriver.*listening on port $GamePort\b" -Quiet) } $process
    return $process
}

function Test-DeniedPeer([int]$GamePort, [string]$Request, [string]$Expected, [string]$Case) {
    $log = Join-Path $output "$Case.log"
    $process = Start-FixtureProcess @("127.0.0.1:${GamePort}?$Request", "-abslog=`"$log`"")
    try {
        Wait-FixtureResult $log { param($file) Select-String -LiteralPath $file -SimpleMatch "from NMT_Failure $Expected" -Quiet } $process
        Write-Output "PASS $Case ($Expected)"
    }
    finally {
        if (!$process.HasExited) { Stop-Process -InputObject $process }
    }
}

function Assert-FixtureReport([string]$Path, [string]$Case, [System.Diagnostics.Process]$Process) {
    Wait-FixtureResult $Path {
        param($file)
        try { $report = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json }
        catch { return $false }
        $test = $report.tests | Where-Object fullTestPath -eq $Case
        if ($test.state -eq 'Fail') { throw "$Case failed. See $file" }
        return $test.state -eq 'Success'
    } $Process
    Write-Output "PASS $Case"
}

try {
    $earlyListen = Start-FixtureHost 'EarlyPeer' $Port
    Test-DeniedPeer $Port 'PeerProfile=ReadyPeer?HostProfile=ReadyHost' 'FixtureHostHasNotEscaped' 'BlockedByHostEscape'
    Stop-Process -InputObject $earlyListen

    $laterPort = $Port + 1
    $listen = Start-FixtureHost 'ReadyHost' $laterPort -Verify
    Test-DeniedPeer $laterPort 'PeerProfile=EarlyPeer?Escaped=1?ChapterId=Fixture.Chapter.A' 'FixturePeerHasNotEscaped' 'BlockedByPeerEscape'
    Test-DeniedPeer $laterPort 'PeerProfile=OtherChapter?ChapterId=Fixture.Chapter.A' 'FixtureIncompatibleChapter' 'BlockedByChapter'
    Test-DeniedPeer $laterPort 'PeerProfile=MissingPeer' 'FixturePeerProfileUnavailable' 'BlockedByUnknownProfile'

    $clientLog = Join-Path $output 'CompatiblePeer.log'
    $clientReport = Join-Path $output 'PeerReport'
    $peer = Start-FixtureProcess @("127.0.0.1:${laterPort}?PeerProfile=ReadyPeer?EntityId=CrimsonSovereign", "-abslog=`"$clientLog`"",
        '-ExecCmds="Automation RunTests WarlockStory.CoopAdmission.Peer"', "-ReportExportPath=`"$clientReport`"")
    Assert-FixtureReport (Join-Path $clientReport 'index.json') 'WarlockStory.CoopAdmission.Peer' $peer
    Assert-FixtureReport (Join-Path $output 'HostReport\index.json') 'WarlockStory.CoopAdmission.Host' $listen
    Write-Output "Reports and logs: $output"
}
finally {
    foreach ($process in $processes) {
        if (!$process.HasExited) { Stop-Process -InputObject $process }
    }
}
