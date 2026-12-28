# Copy a verified three-map package out of an isolated build checkout.
param([Parameter(Mandatory=$true)][string]$WindowsPackage,[switch]$InterfaceBuild,[switch]$CrimsonBuild,[switch]$Navigation)
$ErrorActionPreference='Stop'
$source=(Resolve-Path -LiteralPath $WindowsPackage).Path
$target=if($CrimsonBuild){'Saved/Demo-0.2.2'}elseif($Navigation){'Saved/Demo-0.2.1'}elseif($InterfaceBuild){'Saved/Demo-0.2-UI'}else{'Saved/Demo-0.2'}
$dest=Join-Path (Split-Path $PSScriptRoot) $target
if(Test-Path -LiteralPath $dest){throw "Existing release preserved at $dest"}
$binary='EldermereTheAccursed/Binaries/Win64/EldermereTheAccursed.exe'
if(!(Test-Path -LiteralPath (Join-Path $source $binary)) -or !(Test-Path "$source/EldermereTheAccursed/Content/Paks/*.pak")){throw 'Expected the staged Windows folder'}
$files=@(Get-ChildItem -LiteralPath $source -Recurse -File)
if($files | Where-Object {$_.Extension -in '.sav','.log','.pending' -or $_.Name -eq 'GameUserSettings.ini'}){throw 'User state in stage'}
$staging=Join-Path (Split-Path $dest) ('Verify-02-'+[guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($staging) | Out-Null
$windows=Join-Path $staging 'Windows'
Copy-Item -LiteralPath $source -Destination $windows -Recurse
$manifest=foreach($f in $files){
    $relative=$f.FullName.Substring($source.Length+1)
    $hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $f.FullName).Hash
    if((Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $windows $relative)).Hash -ne $hash){throw "Verification failed for $relative"}
    "$hash  $relative"
}
$manifest | Set-Content -LiteralPath (Join-Path $staging 'SHA256.txt') -Encoding ASCII
[IO.Directory]::Move($staging,$dest)
"Verified $($files.Count) files at $dest"
