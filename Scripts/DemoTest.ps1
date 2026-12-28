param([string]$Name='Journey',[switch]$Capture,[switch]$Measure,[int]$Scale=75,[switch]$Recovery)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$root=$PWD.Path
$exe="$root/Saved/ValemereBuild/Windows/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe"
if(!(Test-Path -LiteralPath $exe)){throw "Build both maps first"}
if($Name -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a simple log label'}
$dir="$root/Saved/Review/Route-$([guid]::NewGuid().ToString('N'))"
[IO.Directory]::CreateDirectory($dir)|Out-Null
$log="$root/Saved/Logs/$Name.log"
$flags=@('/Game/Valemere/L_ValemereStudy','-EldermereDemo','-DemoCheck','-NoSplash','-NoSound','-Unattended','-RenderOffscreen','-windowed','-ForceRes',"-abslog=`"$log`"","-UserDir=`"$dir`"")
if($Capture -or $Measure){
 $flags+=@('-ResX=3440','-ResY=1440',"-ReviewDir=`"$dir`"","-ExecCmds=`"r.ScreenPercentage $Scale,r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.VSync 0,r.MotionBlurQuality 0,t.MaxFPS 0`"")
 if(!$Capture){$flags=$flags | Where-Object {$_ -notlike '-ReviewDir=*'}}
}else{
 $flags+=@('-NullRHI','-benchmark','-fps=40','-benchmarkseconds=240','-ResX=1720','-ResY=720')
}
if($Recovery){$flags+='-DemoRecovery'}
$p=Start-Process -WindowStyle Hidden -FilePath $exe -ArgumentList $flags -PassThru
if(!$p.WaitForExit(360000)){throw "Timeout $($p.Id) inspect $log"}
Select-String -Path $log -Pattern 'JOURNEY ' | ForEach-Object Line
if($p.ExitCode -ne 0 -or !(Select-String 'JOURNEY PASS' $log -Quiet) -or (Select-String 'JOURNEY FAIL|Fatal error:|Ensure condition failed|LogLinker: Warning:.*Failed to load|Error: .*Failed to find' $log -Quiet)){throw "Review $log"}
"PASS $Name, exit 0, isolated at $dir"
