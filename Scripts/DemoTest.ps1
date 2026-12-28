param([switch]$RobeFitting,[switch]$Cine023,[switch]$March,[switch]$LongMarch,[switch]$Crimson,[switch]$Flow,[ValidateSet(0,1,2)][int]$Difficulty=1,[string]$Name='Journey',[switch]$Capture,[switch]$Sound,[switch]$Measure,[switch]$Light,[int]$Scale=75,[switch]$Recovery,[switch]$FullHistory,[string]$WindowsPackage,[switch]$FixedCapture,[switch]$Interface,[int]$Width=3440,[int]$Height=1440)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$root=$PWD.Path
if(!$WindowsPackage){$WindowsPackage="$root/Saved/BriarhavenBuild/Windows"}
$exe=Join-Path $WindowsPackage 'EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe'
if(!(Test-Path -LiteralPath $exe)){throw "Build both maps first"}
if($Name -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a simple log label'}
$dir="$root/Saved/Review/Route-$([guid]::NewGuid().ToString('N'))"
[IO.Directory]::CreateDirectory($dir)|Out-Null
$log="$root/Saved/Logs/$Name.log"
$flags=@('/Game/Valemere/L_ValemereStudy','-EldermereDemo','-DemoCheck','-NoSplash','-NoSound','-Unattended','-RenderOffscreen','-windowed','-ForceRes',"-abslog=`"$log`"","-UserDir=`"$dir`"")
$bond=if($Crimson){'CrimsonSovereign'}else{'UnboundVoid'}
$starter=if($Crimson){'SanguineDrain'}else{'VoidBolt'}
if($Crimson){$flags+='-CrimsonCheck'}
if($Difficulty -eq 0){$flags+='-StoryCheck'}
if($Difficulty -eq 2){$flags+='-HardCheck'}
if($Flow){
    if(!$Crimson -or !$Recovery -or !$FixedCapture){throw 'Use Flow with Crimson, Recovery and FixedCapture'}
    $flags+='-FlowReview'
}
if($LongMarch){$March=$true;$flags+='-LongMarch'}
if($March){
    if($Recovery){throw 'Run Recovery separately from March'}
    $flags+='-MarchCheck'
}
if($Sound){$flags=$flags | Where-Object {$_ -ne '-NoSound'}}
if($Cine023){
    if(!$Sound -or !$Capture -or !$FixedCapture -or $Recovery){throw 'Use Cine023 with -Capture -FixedCapture -Sound and no -Recovery'}
    $flags+='-Cine023'
}
if($Capture -and $Measure){throw 'Capture and timing require separate runs'}
if($FixedCapture){
    if(!$Capture){throw 'FixedCapture requires Capture'}
    # A repeatable 25 ms simulation step for the gallery only. Never publish this run as measured performance.
    $flags+=@('-benchmark','-fps=40','-benchmarkseconds=2100')
}
if($Interface){
    if(!$Capture){throw 'Interface review requires Capture'}
    $flags+='-InterfaceReview'
}
if($Capture){$flags+='-CryptReview'}
if($Capture -or $Measure){
 $quality=if($Light){'sg.PostProcessQuality 1,sg.ShadowQuality 1,sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.EffectsQuality 2,sg.AntiAliasingQuality 1,sg.TextureQuality 2,'}else{''}
 $flags+=@("-ResX=$Width","-ResY=$Height","-ReviewDir=`"$dir`"","-ExecCmds=`"${quality}r.ScreenPercentage $Scale,r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.VSync 0,r.MotionBlurQuality 0,t.MaxFPS 0`"")
 if(!$Capture){$flags=$flags | Where-Object {$_ -notlike '-ReviewDir=*'}}
}else{
 $flags+=@('-NullRHI','-benchmark','-fps=40','-benchmarkseconds=2100','-ResX=1720','-ResY=720')
}
if($FullHistory){$flags+='-FullHistory'}
if($RobeFitting){
    if(!$FixedCapture -or !$Capture){throw 'RobeFitting requires fixed capture'}
    $flags+='-RobeReview'
}
if($Recovery){$flags+='-DemoRecovery'}
$p=Start-Process -WindowStyle Hidden -FilePath $exe -ArgumentList $flags -PassThru
# Keep the process handle alive across timed waits so Windows can return the exit status.
$handle=$p.Handle
if($Measure){
    # No application names, process IDs or external telemetry are recorded.
    $until=[datetime]::UtcNow.AddSeconds(360)
    while([datetime]::UtcNow -lt $until -and !$p.WaitForExit(8500)){
        try{
            $other=0
            $game=0
            $engines=Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine -ErrorAction Stop
            foreach($e in $engines){
                if($e.Name -match 'pid_(\d+).*engtype_3D' -and $e.UtilizationPercentage){
                    if([int]$Matches[1] -eq $p.Id){$game+=$e.UtilizationPercentage}else{$other+=$e.UtilizationPercentage}
                }
            }
            "3D engine sample game=$game other=$other"
        }catch{Write-Warning 'GPU counters unavailable'}
    }
}
if(!$p.WaitForExit($(if($Measure){1000}else{360000}))){throw "Timeout $($p.Id) inspect $log"}
Select-String -Path $log -Pattern 'JOURNEY |SECTION ' | ForEach-Object Line
if($p.ExitCode -ne 0 -or !(Select-String 'JOURNEY PASS' $log -Quiet) -or (Select-String 'JOURNEY FAIL|Fatal error:|Ensure condition failed|LogLinker: Warning:.*Failed to load|Error: .*Failed to find' $log -Quiet)){throw "Review $log (process exit $($p.ExitCode))"}
if($Capture){
    $expected=@(0..16)+@(20..37)
    if($March){$expected=@(0..16)+@(23,24,25,30,31,32,37)}
    if($Crimson){$expected+=@(58..60)}
    if($Flow -and @(Get-ChildItem -LiteralPath $dir -Filter 'Flow*.png').Count -ne 100){throw 'Incomplete flow recording'}
    if($Interface){
        $expected+=@(38..43)+@(46..57)
        if($Recovery){$expected+=@(44,45)}
        if(!(Select-String -LiteralPath $log -Pattern 'JOURNEY UI PASS' -Quiet)){throw 'UI check failed'}
    }
    if($Cine023){
        $expected=@(0,1,2,6,9,10,11,12,14,15,16)
        foreach($id in '05','07','08'){
            if(@(Get-ChildItem -LiteralPath $dir -Filter "Act${id}_*.png").Count -lt 20){throw "Short act $id"}
        }
        if($Crimson -and !(Test-Path "$dir/DrainSource.pcm")){throw 'Missing Drain source'}
    }
    if($RobeFitting -and (!(Test-Path "$dir/FittingRoll04.png") -or !(Test-Path "$dir/FittingCast04.png"))){throw "Missing wardrobe samples at $dir"}
    $missing=@($expected|Where-Object {!(Test-Path -LiteralPath (Join-Path $dir ('Journey{0:D2}.png' -f $_)))})
    if($missing){throw "Missing review frames $missing in $dir"}
}
# Inspect the records the game actually committed. Only inspect this new test root.
$records=Join-Path $dir 'Saved/EldermereDemo02/1'
function Read-DemoRecords([string]$Stream){
    foreach($f in Get-ChildItem -LiteralPath (Join-Path $records $Stream) -Filter *.sav | Sort-Object Name){
        $data=Get-Content -LiteralPath $f.FullName -Raw
        if($Recovery -and $data -eq 'bad record'){continue}
        if($data -notmatch '^ELD1\|[A-F0-9]{8}\|'){throw "Unexpected save format $($f.Name)"}
        ($data -split '\|',3)[2] | ConvertFrom-Json
    }
}
$auto=@(Read-DemoRecords Auto)
if(($auto.stage | Select-Object -Unique) -join ',' -ne 'Dawn,Farm,Request,Escort,Flight,Arrival,First,Seal,Gallery,Threshold,Victory,Surface,Settlement'){throw 'Incomplete checkpoint sequence'}
foreach($s in $auto){
    $bytes=[Convert]::FromBase64String($s.explored).Length
    if($bytes -ne 15360 -and ($bytes -ne 368160 -or $s.stage -notin 'Surface','Settlement')){throw 'Exploration snapshot missing'}
    if($s.identity -ne $auto[0].identity -or $s.bond -ne $bond -or $s.profession -ne 'Farmer' -or $s.difficulty -ne $Difficulty -or $s.cloth -ne 1){throw 'Changed character identity'}
    $early=$s.stage -in 'Dawn','Farm','Request','Escort','Flight','Arrival'
    $escaped=$s.stage -in 'Surface','Settlement'
    if($early -and $s.loadout.Count){throw 'Premature access'}
    if(!$early -and !$escaped -and ($s.loadout -join ',') -ne "$starter,,,"){throw 'Intro slot leak'}
    if(!$escaped -and $s.taint -ne 0){throw 'Early corruption'}
    if($escaped -and (!$s.equipped -or ($s.loadout -join ',') -ne "$starter,SoulStrike,,")){throw 'Missing equipped rune'}
}
$wins=@($auto | Where-Object stage -eq 'Victory')
if(!($auto | Where-Object {$_.vault -and $_.cache})){throw "Missed optional branches"}
if($wins.Count -ne 5 -or $wins[0].claimed -or !$wins[1].claimed -or $wins[1].gold-$wins[0].gold -ne 15 -or $wins[0].xp -ne 205){throw 'Unexpected reward transaction'}
if(($wins.robed -join ',') -ne 'False,False,True,False,True' -or
    @($wins|Where-Object {$_.robeId -eq 'AccursedMantle01'}).Count -ne 3 -or
    @($auto|Where-Object {$_.stage -in 'Settlement','Surface' -and (!$_.robed -or $_.robeId -ne 'AccursedMantle01')}).Count){throw 'Robe transaction mismatch'}
if($March -and !(Select-String 'JOURNEY PASS march return' $log -Quiet)){throw 'Return run missing'}
if($Recovery){
    if(!(Select-String 'JOURNEY PASS manual timeline retry and two independent characters' $log -Quiet)){throw 'Missing timeline verification'}
    $otherSlot=@(Get-ChildItem -LiteralPath "$records/../3/Auto" -Filter *.sav)
    if($otherSlot.Count -ne 1){throw 'Unexpected second campaign saves'}
    $alternate=(((Get-Content -LiteralPath $otherSlot[0].FullName -Raw) -split '\|',3)[2] | ConvertFrom-Json)
    if($alternate.bond -eq $bond -or $alternate.name -ne 'Elm' -or $alternate.identity -eq $auto[0].identity -or $alternate.stage -ne 'Dawn' -or $alternate.difficulty -ne 0 -or $alternate.claimed){throw 'Second identity contaminated'}
    if((Get-Content -LiteralPath "$records/../2/Auto/123.sav" -Raw) -ne 'ELD2|reserved'){throw 'Unsupported record modified'}
    $manual=@(Read-DemoRecords Manual)
    if($manual.Count -ne 1 -or $manual[0].stage -ne 'Threshold' -or $manual[0].claimed -or $manual[0].xp -ne 85 -or $manual[0].identity -ne $auto[0].identity){throw 'Manual snapshot contaminated'}
    if(!(Test-Path "$records/Auto/*.pending") -or !(Test-Path "$records/../2/Auto/123.sav")){throw 'Missing preservation fixtures'}
}
"PASS $Name, exit 0, $($auto.Count) consistent autosaves, isolated at $dir"
