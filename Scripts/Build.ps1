param([string]$Engine='F:/EpicGames/UE_5.9',[switch]$Game,[switch]$Package,[switch]$ActionPatch,[switch]$Valemere)
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$project=(Resolve-Path 'EldermereTheAccursed.uproject').Path
$batch="$Engine/Engine/Build/BatchFiles"
$targets=@('EldermereTheAccursedEditor')
if ($Game -or $Package) {$targets+='EldermereTheAccursed'}
foreach ($target in $targets) {
    & "$batch/Build.bat" $target Win64 Development "-Project=$project" -NoHotReload -MaxParallelActions=4
    if ($LASTEXITCODE) {throw "Build failed for $target"}
}
$modules=(Get-Content 'Binaries/Win64/UnrealEditor.modules' -Raw | ConvertFrom-Json).Modules
if ($modules.WarlockStory -or !$modules.EldermereTheAccursed) {throw 'Unexpected module manifest. Use a clean isolated worktree.'}
if ($Package) {
    $content=@('-cook')
    $maps='/Game/Prototype/L_ArcaneTestingGrounds'
    if($Valemere){
        if($ActionPatch){throw 'Valemere requires a fresh cook'}
        $maps+='+/Game/Valemere/L_ValemereStudy+/Game/Crypt02/L_BriarhavenCrypt'
        $content+="-stagingdirectory=$PWD/Saved/BriarhavenBuild"
    }
    if($ActionPatch){
        # Only code changed since the full cook. Keep the existing packaged playtest intact.
        if(!(Test-Path 'Saved/Cooked/Windows')){throw 'Run the full -Package build first'}
        $content=@('-skipcook',"-stagingdirectory=$PWD/Saved/ActionBuild")
    }
    & "$batch/RunUAT.bat" BuildCookRun "-project=$project" -platform=Win64 -clientconfig=Development -nocompile -nocompileeditor -skipbuildeditor -skipbuild -nop4 -unattended @content "-map=$maps" -stage -pak -NoDebugInfo -utf8output
    if ($LASTEXITCODE) {throw 'Package failed'}
    if(!$ActionPatch -and !$Valemere){Set-Content Saved/ActiveBuild.txt -Encoding ascii -Value 'StagedBuilds'}
}
