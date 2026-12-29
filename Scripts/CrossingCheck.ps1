param([switch]$Rotation,[switch]$Sound,[string]$CopySlot,[string]$Name='Cart',[switch]$Crimson,[switch]$Soul,[switch]$Capture,[switch]$Measure,[int]$Width=1920,[int]$Height=1080,[string]$Package='Saved/BeyondBuild/Windows')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
if($Name -notmatch '^[A-Za-z0-9]+$' -or ($Measure -and $Capture)){throw 'Use independent named checks'}
$exe=(Resolve-Path "$Package/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe").Path
$dir="$PWD/Saved/Review/Route-$([guid]::NewGuid().ToString('N'))"
[void][IO.Directory]::CreateDirectory($dir)
$log="$PWD/Saved/Logs/$Name.log"
Write-Output $dir
$flags=@('/Game/Valemere/L_ValemereStudy','-EldermereDemo','-DemoCheck','-CrossingCheck','-Unattended','-RenderOffscreen','-NoSound','-NoSplash','-Windowed','-ForceRes',('-UserDir="'+$dir+'"'),('-abslog="'+$log+'"'),"-ResX=$Width","-ResY=$Height")
if($CopySlot){
    $to="$dir/Saved/EldermereDemo02/1/Auto"
    [void][IO.Directory]::CreateDirectory($to)
    Copy-Item -LiteralPath $CopySlot -Destination $to
    $flags+='-CheckImport'
}
if($Rotation){$flags+='-CheckRotation'}
if($Sound){$flags=$flags|Where-Object {$_ -ne '-NoSound'}}
if($Measure){$flags+='-RoadProfile'}
if(!$Measure){$flags+=@('-benchmark','-fps=40','-benchmarkseconds=600')}
if($Crimson){$flags+='-CrimsonCheck'}
if($Soul){$flags+='-LearnSoul'}
if($Capture){$flags+=@('-CryptReview',('-ReviewDir="'+$dir+'"'))}
if(!$Capture -and !$Measure){$flags+='-NullRHI'}else{$flags+='-ExecCmds="r.ScreenPercentage 75,r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.VSync 0,r.MotionBlurQuality 0,t.MaxFPS 0"'}
$p=Start-Process -WindowStyle Hidden -FilePath $exe -ArgumentList $flags -PassThru
$h=$p.Handle
if(!$p.WaitForExit(480000)){throw "Timeout $log"}
Select-String -Path $log -Pattern 'CROSS |JOURNEY FAIL|JOURNEY PASS|Error:|Fatal error'|Select-Object -Last 8|ForEach-Object Line
if($p.ExitCode -ne 0 -or !(Select-String 'JOURNEY PASS Beyond' $log -Quiet) -or (Select-String 'JOURNEY FAIL|Fatal error|Ensure condition failed|Missing Vellum' $log -Quiet)){throw "Inspect $log"}
if($Capture){foreach($k in 'Offer','Merchant','Quest','Camp','Equipment','Learn','Spells'){if(!(Test-Path "$dir/$k.png")){throw "Missing $k"}}}
"PASS $Name"
