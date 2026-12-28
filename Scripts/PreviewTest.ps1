param([string]$Stage='Saved/BriarhavenBuild/Windows',[int]$Port=17857,[int]$Seconds=18,[switch]$Render,[switch]$Network,[switch]$Reject,[switch]$Separate)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$exe=(Resolve-Path "$Stage/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe").Path
$dir=Join-Path $PWD ('Saved/Pair-'+[guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($dir)|Out-Null
Write-Output $dir
$env:ELDERMERE_TEST_INVITE=[guid]::NewGuid().ToString('N').ToUpperInvariant()
$key=$env:ELDERMERE_TEST_INVITE
$jobs=[Collections.Generic.List[Diagnostics.Process]]::new()
function Start-PreviewProbe([string]$Side,[string[]]$Flags){
    $options=@('/Game/Valemere/L_ValemereStudy','-PrivatePreview','-MPProbe','-MULTIHOME=127.0.0.1',"-ProbePort=$Port",'-NoSplash','-NoSound','-Unattended',"-UserDir=$dir/$Side","-abslog=$dir/$Side.log")
    if($Render){$options+=@('-RenderOffscreen','-Windowed','-ForceRes','-ResX=3440','-ResY=1440')}else{$options+=@('-NullRHI','-ExecCmds="t.MaxFPS 75"')}
    if($Network){$options+=@('-PktLag=65','-PktLoss=2')}
    if($Separate){$options+='-MPSeparate'}
    $jobs.Add((Start-Process -WindowStyle Hidden -FilePath $exe -ArgumentList ($options+$Flags) -PassThru))
}
function Wait-ProbeLog($Side,$Pattern){
    for($i=0;$i -lt 100;$i++){
        Start-Sleep -Milliseconds 300
        if((Test-Path "$dir/$Side.log") -and (Select-String -Quiet $Pattern "$dir/$Side.log")){return}
        if($jobs[-1].HasExited){break}
    }
    throw "$Side missing $Pattern"
}
try{
    Start-PreviewProbe server @('-MPHost')
    Wait-ProbeLog server 'MP listen ready'
    if($Reject){
        Start-PreviewProbe version @('-MPWrongBuild')
        Wait-ProbeLog version 'Different build|FailureReceived.*Version'
        $env:ELDERMERE_TEST_INVITE=[guid]::NewGuid().ToString('N').ToUpperInvariant()
        Start-PreviewProbe invalid @('-MPBlood')
        Wait-ProbeLog invalid 'MP refused'
        $env:ELDERMERE_TEST_INVITE=$key
        Start-Sleep -Seconds 2
    }
    Start-PreviewProbe guest @('-MPBlood')
    Wait-ProbeLog guest 'MP ready'
    if($Reject){
        Start-PreviewProbe full @()
        Wait-ProbeLog full 'Session full|FailureReceived.*Full'
        $jobs[3].Kill()
        Wait-ProbeLog server 'MP peer removed'
        Start-PreviewProbe retry @('-MPBlood')
        Wait-ProbeLog retry 'MP ready'
    }
    Start-Sleep -Seconds $Seconds
}finally{
    foreach($p in $jobs){if(!$p.HasExited -and $p.Path -eq $exe){$p.Kill();$p.WaitForExit()}}
    $env:ELDERMERE_TEST_INVITE=$null
    Select-String 'MP (ready|admitted|hit|refused|probe |dodge|peer removed|enemy defeated)|Fatal error|Assertion failed' "$dir/*.log"|Select-Object -Last 12|ForEach-Object Line
}
