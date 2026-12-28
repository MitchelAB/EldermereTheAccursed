param([switch]$PresentationBuild,[string]$Engine='F:/EpicGames/UE_5.9',[switch]$Editor,[string]$Name='Smoke',[switch]$Headless,[int]$Width=1280,[int]$Height=720,[int]$Scale=100,[string[]]$Extra=@(),[switch]$ActionPatch,[switch]$Valemere)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$root=$PWD.Path
$stage=if($PresentationBuild){'Build023'}elseif($Valemere){'BriarhavenBuild'}elseif($ActionPatch){'ActionBuild'}else{'StagedBuilds'}
$exe="$root/Saved/$stage/Windows/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe"
$arguments=@()
if($Editor){
    $exe="$Engine/Engine/Binaries/Win64/UnrealEditor.exe"
    $arguments+=@(('"' + $root + '/EldermereTheAccursed.uproject"'),'-game','-DDC=NoShared','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False')
}
if(!(Test-Path -LiteralPath $exe)){throw "Build first. Missing $exe"}
$log="$root/Saved/Logs/$Name.log"
$profile="$root/Saved/Review/Profile-$([guid]::NewGuid().ToString('N'))"
if ($Extra -contains '-CastCheck') {$profile="$root/Saved/Review/KeyRestart"}
[IO.Directory]::CreateDirectory($profile)|Out-Null
$map="L_ArcaneTestingGrounds"
if($Extra -contains '-ValeCheck'){
    $map='L_ValemereStudy'
    if($Editor){$arguments=@($arguments[0],'/Game/Valemere/L_ValemereStudy')+$arguments[1..($arguments.Length-1)]}
    else{$arguments+=@('/Game/Valemere/L_ValemereStudy')}
}
$arguments+=@('-NoSplash','-NoSound','-Unattended','-RenderOffscreen','-windowed',"-ResX=$Width","-ResY=$Height",'-ForceRes',"-abslog=`"$log`"","-UserDir=`"$profile`"")
if ($Headless){$arguments+='-NullRHI'}
if ($Extra.Count -eq 0) {$arguments+=@('-benchmark','-benchmarkseconds=4','-fps=30')}
$arguments+=@("-ExecCmds=`"r.ScreenPercentage $Scale,r.DynamicRes.OperationMode 0,r.VSync 0,r.MotionBlurQuality 0`"")
$arguments+=$Extra
$proc=Start-Process -WindowStyle Hidden -FilePath $exe -ArgumentList $arguments -PassThru
if(!$proc.WaitForExit(360000)){throw "Smoke timeout, inspect process $($proc.Id) and $log"}
if($proc.ExitCode -ne 0){throw "Exit $($proc.ExitCode) see $log"}
$run=Get-Content -LiteralPath $log -Raw
if ($run -notmatch "Bringing World .*/$map" -or $run -match 'Fatal error:|Failed to load /Script/WarlockStory|LogLinker: Warning:.*Failed to load|Error: .*Failed to find|Ensure condition failed'){throw "Review load failures in $log"}
if($run -match 'TRIAL FAIL' -or (($Extra -match 'Check') -and $run -notmatch 'TRIAL PASS')){throw "Gameplay check failed. See $log"}
"PASS $Name - isolated $map, exit 0"
