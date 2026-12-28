param([string]$Engine='F:/EpicGames/UE_5.9')
# Reproduce the installed UE template subset locally. Never publish engine template sources.
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$src="$Engine/Templates/TemplateResources/High/Characters/Content"
$todo=[Collections.Generic.Queue[string]]::new()
$seen=@{}
foreach($id in 'Meshes/SKM_Manny_Simple','Anims/Unarmed/MM_Idle','Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd','Anims/Unarmed/Jump/MM_Dash'){
    $todo.Enqueue("Mannequins/$id")
}
while ($todo.Count) {
    $id=$todo.Dequeue()
    if ($seen[$id]) {continue}
    $seen[$id]=$true
    $from="$src/$id.uasset"
    if (!(Test-Path -LiteralPath $from)) {throw "Missing UE 5.9 template file $id"}
    $to="$PWD/Content/Characters/$id.uasset"
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($to)) | Out-Null
    if (!(Test-Path -LiteralPath $to)){Copy-Item -LiteralPath $from -Destination $to}
    if ((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw "Preserving differing local asset $id"}
    $ascii=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($from))
    foreach($m in [regex]::Matches($ascii,'/Game/Characters/([a-zA-Z0-9_/]+)')){
        $ref=$m.Groups[1].Value
        if(Test-Path -LiteralPath "$src/$ref.uasset") {$todo.Enqueue($ref)}
    }
}
"Local UE template dependencies verified: $($seen.Count)"
