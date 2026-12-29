param([Parameter(Mandatory)][string]$Stage,[Parameter(Mandatory)][string]$Output,[Parameter(Mandatory)][string]$Id,[Parameter(Mandatory)][string]$Revision,[Parameter(Mandatory)][string]$Mode,[Parameter(Mandatory)][string]$Guide,[string]$Engine='F:/EpicGames/UE_5.9')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
if($Id -notmatch '^[a-zA-Z0-9._-]+$' -or $Mode -notmatch '^-[a-zA-Z]+$' -or $Revision -notmatch '^[0-9a-f]{40}$'){throw 'Invalid package parameters'}
$src=(Resolve-Path $Stage).Path
$dir=Join-Path $Output $Id
if((Test-Path $dir) -or (Test-Path "$dir.zip")){throw 'Choose a fresh output path'}
if(!(Test-Path "$src/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe")){throw 'Missing game'}
foreach($f in Get-ChildItem -LiteralPath $src -Recurse -File){
  $r=$f.FullName.Substring($src.Length+1)
  if($r -match '^Manifest_|^EldermereTheAccursed.exe$|[\\/]VkLayer_|[\\/]d3d12SDKLayers.dll$'){continue}
  if($r -match '(^|[\\/])(Source|Saved|Intermediate|DerivedDataCache|Profiles|Logs|\.git)([\\/]|$)|\.(pdb|log|sav|blend|py|dmp|webp|key|pem)$'){throw "Unexpected file $r"}
  $to=Join-Path "$dir/Windows" $r
  [void][IO.Directory]::CreateDirectory((Split-Path $to))
  Copy-Item -LiteralPath $f.FullName -Destination $to
}
$redist="$Engine/Engine/Extras/Redist/en-us/vc_redist.x64.exe"
if((Get-AuthenticodeSignature -LiteralPath $redist).Status -ne 'Valid'){throw 'Verify signed redistributable'}
Copy-Item -LiteralPath $redist -Destination $dir
Copy-Item -LiteralPath $Guide -Destination "$dir/READ ME.txt"
@"
@echo off
setlocal
cd /d "%~dp0"
if not exist "Profiles" mkdir "Profiles"
if not exist "Profiles" goto failed
start "" "%~dp0Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe" /Game/Valemere/L_ValemereStudy $Mode -NoSplash -UserDir="%~dp0Profiles" -WindowedFullscreen -ExecCmds="r.DynamicRes.OperationMode 0,r.AntiAliasingMethod 4,r.ScreenPercentage 75,r.MotionBlurQuality 0,t.MaxFPS 120"
exit /b
:failed
echo Extract the full archive to a writable folder.
pause
"@ |Set-Content -Encoding ascii -Path "$dir/Play.cmd"
"$Id | Windows x64 Development | UE 5.9 | $Revision" | Set-Content -Encoding ascii -Path "$dir/BUILD.txt"
$root=(Resolve-Path $dir).Path
$files=Get-ChildItem $root -Recurse -File
$files|ForEach-Object {"$((Get-FileHash -LiteralPath $_.FullName).Hash)  $($_.FullName.Substring($root.Length+1))"}|Set-Content "$root/SHA256.txt" -Encoding ascii
[IO.Compression.ZipFile]::CreateFromDirectory($root,"$root.zip",[IO.Compression.CompressionLevel]::Optimal,$false)
$hash=(Get-FileHash -LiteralPath "$root.zip").Hash
"$hash  $Id.zip"|Set-Content "$root.zip.sha256" -Encoding ascii
"$root.zip  $hash  $((Get-Item "$root.zip").Length) bytes"
