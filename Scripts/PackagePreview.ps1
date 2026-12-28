param([string]$Stage='Saved/BriarhavenBuild/Windows',[string]$Engine='F:/EpicGames/UE_5.9',[string]$Output='Saved/Packages')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root=Join-Path $Output 'Eldermere The Accursed - Multiplayer Technical Preview v0.0.1'
if((Test-Path $root) -or (Test-Path "$root.zip")){throw 'Use a new output directory to preserve previous builds.'}
$stage=(Resolve-Path $Stage).Path
if(!(Test-Path "$stage/EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe")){throw 'Run Scripts/Build.ps1 -Package -Valemere first'}
$null=New-Item -ItemType Directory -Path "$root/Windows" -Force
foreach($f in Get-ChildItem -File -Recurse -LiteralPath $stage){
    $rel=$f.FullName.Substring((Resolve-Path $stage).Path.Length+1)
    if($rel -match '(^|[\\/])(Saved|Profiles|Logs|Intermediate|DerivedDataCache)([\\/]|$)|\.(pdb|log|sav|dmp)$|^Manifest_'){continue}
    $to=Join-Path "$root/Windows" $rel
    $null=New-Item -ItemType Directory -Force -Path (Split-Path $to)
    Copy-Item -LiteralPath $f.FullName -Destination $to
}
Copy-Item -LiteralPath 'Scripts/Play Multiplayer.cmd' -Destination $root
Copy-Item -LiteralPath 'Docs/MultiplayerPreview.md' -Destination "$root/READ ME.txt"
Copy-Item -LiteralPath "$Engine/Engine/Extras/Redist/en-us/vc_redist.x64.exe" -Destination $root
[IO.Compression.ZipFile]::CreateFromDirectory((Resolve-Path $root).Path,"$((Resolve-Path $root).Path).zip",[IO.Compression.CompressionLevel]::Fastest,$false)
$zip=[IO.Compression.ZipFile]::OpenRead((Resolve-Path "$root.zip").Path)
try{
    foreach($entry in $zip.Entries){
        $stream=$entry.Open()
        try{$stream.CopyTo([IO.Stream]::Null)}finally{$stream.Dispose()}
        if($entry.Length -ne (Get-Item -LiteralPath (Join-Path $root $entry.FullName)).Length){throw 'Archive size mismatch'}
    }
    "ZIP verified $($zip.Entries.Count) entries"
}finally{$zip.Dispose()}
Get-FileHash -LiteralPath "$root.zip"|Format-List Hash,Path
