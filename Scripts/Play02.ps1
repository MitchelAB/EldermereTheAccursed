param([switch]$Beyond,[switch]$Import023,[switch]$PresentationBuild,[switch]$Fresh,[switch]$CrimsonBuild,[switch]$Navigation,[switch]$Light,[switch]$Native,[switch]$FullHistory,[switch]$InterfaceBuild)
$ErrorActionPreference='Stop'
if($Light -and $Native){throw 'Select either -Light or -Native.'}
$root=Split-Path $PSScriptRoot
if($Import023 -and !$Beyond){throw 'Choose Beyond for a legacy import.'}
$target=if($Beyond){'Saved/Demo-0.3'}elseif($PresentationBuild){'Saved/Demo-0.2.3'}elseif($CrimsonBuild){'Saved/Demo-0.2.2'}elseif($Navigation){'Saved/Demo-0.2.1'}elseif($InterfaceBuild){'Saved/Demo-0.2-UI'}else{'Saved/Demo-0.2'}
$build=Join-Path $root $target
$exe=Join-Path $build 'Windows/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe'
if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "Missing v0.2 package at $exe. See Docs/Interface02.md."}
$profiles=Join-Path $build 'Profiles'
[IO.Directory]::CreateDirectory($profiles) | Out-Null
# Sort by creation time rather than last write. Loading an older profile must not change the default.
$last=Get-ChildItem -LiteralPath $profiles -Directory | Where-Object Name -Match '^Player-[a-f0-9]{32}$' | Sort-Object CreationTimeUtc -Descending | Select-Object -First 1
if($Import023){
    $prior=Get-ChildItem -LiteralPath "$root/Saved/Demo-0.2.3/Profiles" -Directory | Where-Object {
        $_.Name -match '^Player-[a-f0-9]{32}$' -and (Test-Path "$($_.FullName)/Saved/EldermereDemo02")
    } | Sort-Object CreationTimeUtc -Descending | Select-Object -First 1
    if(!$prior){throw 'No local v0.2.3 campaign found. Use Play Beyond the Crypt.cmd to start fresh.'}
    $targetDir=Join-Path $profiles ('Import-'+[guid]::NewGuid().ToString('N'))
    $records=Join-Path $prior.FullName 'Saved/EldermereDemo02'
    $saves=Get-ChildItem -LiteralPath $records -File -Recurse -Filter *.sav
    if(!$saves){throw 'No records to import'}
    foreach($f in $saves){
        $path=$f.FullName.Substring($records.Length+1)
        if($path -notmatch '^[123]\\(Manual|Auto)\\[0-9]+\.sav$'){throw 'Unexpected file in save folder'}
        $copy=Join-Path "$targetDir/Saved/EldermereDemo02" $path
        [void][IO.Directory]::CreateDirectory((Split-Path $copy))
        Copy-Item -LiteralPath $f.FullName -Destination $copy
        if((Get-FileHash -LiteralPath $copy).Hash -ne (Get-FileHash -LiteralPath $f.FullName).Hash){throw 'Import verification failed'}
    }
    $profile=Join-Path $profiles ('Player-'+[guid]::NewGuid().ToString('N'))
    Rename-Item -LiteralPath $targetDir -NewName (Split-Path $profile -Leaf)
}elseif($Fresh -or !$last){
    $profile=Join-Path $profiles ('Player-'+[guid]::NewGuid().ToString('N'))
    [IO.Directory]::CreateDirectory($profile) | Out-Null
}else{$profile=$last.FullName}
$scale=if($Light){58}elseif($Native){100}else{75}
$quality=if($Light){'sg.PostProcessQuality 1,sg.ShadowQuality 1,sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.EffectsQuality 2,sg.AntiAliasingQuality 1,sg.TextureQuality 2,'}else{''}
$commands=$quality+"r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage $scale,r.MotionBlurQuality 0,t.MaxFPS 120"
$flags=@('/Game/Valemere/L_ValemereStudy','-EldermereDemo',('-UserDir="'+$profile+'"'),'-WindowedFullscreen','-ResX=3440','-ResY=1440','-NoSplash',('-ExecCmds="'+$commands+'"'))
if($FullHistory){$flags+='-FullHistory'}
Write-Host "$target  /  $profile"
Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory $root
