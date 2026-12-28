param([switch]$PresentationBuild,[switch]$Fresh,[switch]$CrimsonBuild,[switch]$Navigation,[switch]$Light,[switch]$Native,[switch]$FullHistory,[switch]$InterfaceBuild)
$ErrorActionPreference='Stop'
if($Light -and $Native){throw 'Select either -Light or -Native.'}
$root=Split-Path $PSScriptRoot
$target=if($PresentationBuild){'Saved/Demo-0.2.3'}elseif($CrimsonBuild){'Saved/Demo-0.2.2'}elseif($Navigation){'Saved/Demo-0.2.1'}elseif($InterfaceBuild){'Saved/Demo-0.2-UI'}else{'Saved/Demo-0.2'}
$build=Join-Path $root $target
$exe=Join-Path $build 'Windows/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe'
if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "Missing v0.2 package at $exe. See Docs/Interface02.md."}
$profiles=Join-Path $build 'Profiles'
[IO.Directory]::CreateDirectory($profiles) | Out-Null
# Sort by creation time rather than last write. Loading an older profile must not change the default.
$last=Get-ChildItem -LiteralPath $profiles -Directory | Where-Object Name -Match '^Player-[a-f0-9]{32}$' | Sort-Object CreationTimeUtc -Descending | Select-Object -First 1
if($Fresh -or !$last){
    $profile=Join-Path $profiles ('Player-'+[guid]::NewGuid().ToString('N'))
    [IO.Directory]::CreateDirectory($profile) | Out-Null
}else{$profile=$last.FullName}
$scale=if($Light){58}elseif($Native){100}else{75}
$quality=if($Light){'sg.PostProcessQuality 1,sg.ShadowQuality 1,sg.GlobalIlluminationQuality 1,sg.ReflectionQuality 1,sg.EffectsQuality 2,sg.AntiAliasingQuality 1,sg.TextureQuality 2,'}else{''}
$commands=$quality+"r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage $scale,r.MotionBlurQuality 0,t.MaxFPS 120"
$flags=@('/Game/Valemere/L_ValemereStudy','-EldermereDemo',('-UserDir="'+$profile+'"'),'-WindowedFullscreen','-ResX=3440','-ResY=1440','-NoSplash',('-ExecCmds="'+$commands+'"'))
if($FullHistory){$flags+='-FullHistory'}
Write-Host "Demo 0.2  /  $profile"
Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory $root
