param([string]$Label='Craft')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$doc=Get-Content Development.html -Raw
if(!$doc.Contains((git rev-parse --short HEAD).Trim())){throw 'Regenerate the report after committing'}
$media=[regex]::Matches($doc,'src=[''"]([^''"]+)[''"]')
foreach($m in $media){
    $src=$m.Groups[1].Value
    if(!(Test-Path -LiteralPath $src -PathType Leaf)){throw "Missing report source $src"}
}
$layout=Get-Content Assets/Valemere/Layout.json -Raw | ConvertFrom-Json
$inventory=Get-Content Docs/AssetRegistry.md -Raw
$build=Get-Content "Saved/Logs/${Label}Build.log" -Raw
if($build -notmatch 'BUILD SUCCESSFUL' -or $build -match 'Failed to compile Material|Failed to compile shader'){throw 'Inspect cook and shader logs'}
foreach($case in 'Action','Walk','Cast','Bond'){
    $run=Get-Content "Saved/Logs/$Label$case.log" -Raw
    if($run -notmatch 'TRIAL PASS' -or $run -match 'TRIAL FAIL'){throw "Failed combat range $case"}
}
$runStart=(Get-Item "Saved/Logs/${Label}Build.log").LastWriteTimeUtc
foreach($mesh in $layout.parts.PSObject.Properties.Name){
    if(!$doc.Contains("Saved/Review/Kit/$mesh.png")){throw "Missing preview of $mesh"}
    if(!$inventory.Contains("| $mesh | $($layout.parts.$mesh.tris) |")){throw "Inventory out of sync for $mesh"}
    foreach($path in "Assets/Valemere/SM_$mesh.fbx","Content/Valemere/SM_$mesh.uasset"){
        if(!(Test-Path -LiteralPath $path -PathType Leaf)){throw "Missing asset $path"}
    }
}
$frames=Get-ChildItem Saved/Review/Vale*.png
if($frames.Count -ne 16){throw 'Expected 16 distinct captures'}
foreach($frame in $frames){
    if($frame.LastWriteTimeUtc -lt $runStart){throw "Stale gameplay screenshot $frame"}
    if(!$doc.Contains("Saved/Review/$($frame.Name)")){throw "Missing from gallery $frame"}
    $stream=$frame.OpenRead()
    try{
        $header=[byte[]]::new(24)
        $stream.ReadExactly($header,0,24)
        if([BitConverter]::ToString($header,16,8) -ne '00-00-0D-70-00-00-05-A0'){throw "Expected 3440 x 1440 PNG $frame"}
    }finally{$stream.Dispose()}
}
foreach($mode in 'Images','Native','TSR'){
    $log=Get-Content "Saved/Logs/$Label$mode.log" -Raw
    if($log -notmatch 'TRIAL PASS Vale 21 stops' -or $log -match 'TRIAL FAIL'){throw "Failed route $mode"}
    if(([regex]::Matches($log,'TRIAL Vale stop \d+ ')).Count -ne 21){throw "Missing stops $mode"}
    if($mode -eq 'Images'){continue}
    $scale=if($mode -eq 'Native'){100}else{75}
    if($log -notmatch "TRIAL Vale perf 3440x1440 scale $scale AA 4 .* FPS ([0-9.]+) mean ([0-9.]+)"){throw "Unexpected settings or missing timing for $mode"}
    if(!$doc.Contains($Matches[1]) -or !$doc.Contains($Matches[2])){throw "Update report measurements for $mode"}
}
if($doc.Contains('id="roadside"')){
    foreach($key in 'Plan','Handcart','Waypost','BrokenWheel'){
        $view="Saved/Review/Roadside/$key.svg"
        $drawing=[xml](Get-Content -LiteralPath $view -Raw)
        if($drawing.DocumentElement.LocalName -ne 'svg' -or !$doc.Contains($view)){throw "Check drawing $view"}
    }
    foreach($key in 'Handcart','Waypost','BrokenWheel','LaneVerges','CryptVerges','WoodlandRoots'){
        $folder=if($key -in 'Handcart','Waypost','BrokenWheel'){'Roadside'}else{'Banks'}
        foreach($file in "Assets/Valemere/$folder/SM_$key.fbx","Assets/Valemere/$folder/$folder.blend","Content/Valemere/Roadside/SM_$key.uasset"){
            if((Get-Item -LiteralPath $file).Length -le 0){throw "Empty file $file"}
        }
    }
    $walk=Get-Content Saved/Logs/RoadsideWalk.log -Raw
    if($walk -notmatch 'NullDrv' -or $walk -notmatch 'TRIAL PASS Vale 21 stops' -or $walk -match 'TRIAL FAIL' -or ([regex]::Matches($walk,'TRIAL Vale stop \d+ ')).Count -ne 21){throw 'Check roadside walk log'}
    'PASS roadside drawings, sources, imports and headless route'
}
if($doc.Contains('id="approach"')){
    foreach($key in 'Stairs','HillsideCrypt','Woodpile','RainTub','ChoppingBlock'){
        $view="Saved/Review/Approach/$key.svg"
        $drawing=[xml](Get-Content -LiteralPath $view -Raw)
        if($drawing.DocumentElement.LocalName -ne 'svg' -or !$doc.Contains($view)){throw "Missing drawing $view"}
        if($key -eq 'Stairs'){continue}
        $folder=if($key -eq 'HillsideCrypt'){'Threshold'}else{'Workyard'}
        foreach($file in "Assets/Valemere/$folder/SM_$key.fbx","Assets/Valemere/$folder/$folder.blend","Content/Valemere/$folder/SM_$key.uasset"){
            if((Get-Item -LiteralPath $file).Length -le 0){throw "Empty file $file"}
        }
    }
    $proof=Get-Content Saved/Logs/ApproachVerify.log -Raw
    $walk=Get-Content Saved/Logs/ApproachWalk.log -Raw
    if($proof -notmatch 'NullDrv' -or $proof -notmatch 'APPROACH closed door collision PASS' -or $proof -notmatch 'APPROACH CHECK PASS 4 meshes, 3 blockers, 27 collision hits' -or $proof -notmatch 'existing level verified without writes'){throw 'Verify saved threshold collision'}
    if($walk -notmatch 'NullDrv' -or $walk -notmatch 'TRIAL PASS Vale 21 stops' -or $walk -match 'TRIAL FAIL'){throw 'Check current approach route'}
    foreach($i in 0..20){if($walk -notmatch "TRIAL Vale stop $i "){throw "Missing approach stop $i"}}
    'PASS fitted crypt and workyard assets, drawings, saved collision and approach walk'
}
if($doc.Contains('id="green"')){
    foreach($key in 'Plan','WindlassWell','CrookedLantern','WovenHurdle','ByreWalk','WellFlags'){
        $view="Saved/Review/Green/$key.svg"
        $drawing=[xml](Get-Content -LiteralPath $view -Raw)
        if($drawing.DocumentElement.LocalName -ne 'svg' -or !$doc.Contains($view)){throw "Check $view"}
        if($key -eq 'Plan'){continue}
        $folder=if($key -eq 'WovenHurdle'){'Wattle'}elseif($key -in 'ByreWalk','WellFlags'){'Green'}else{'Wellhouse'}
        foreach($file in "Assets/Valemere/$folder/SM_$key.fbx","Assets/Valemere/$folder/$folder.blend","Content/Valemere/$folder/SM_$key.uasset"){
            if((Get-Item -LiteralPath $file).Length -le 0){throw "Empty file $file"}
        }
    }
    foreach($count in 21,29){
        $run=if($count -eq 21){'GreenWalk'}else{'GreenDetails'}
        $walk=Get-Content "Saved/Logs/$run.log" -Raw
        if($walk -notmatch 'NullDrv' -or $walk -notmatch "TRIAL PASS Vale $count stops" -or $walk -match 'TRIAL FAIL'){throw "Check $run"}
        for($i=0;$i -lt $count;$i++){if($walk -notmatch "TRIAL Vale stop $i "){throw "Missing $run stop $i"}}
        if($count -eq 29){
            if($walk -notmatch 'TRIAL Vale byre 25 walkable floor hits'){throw 'Missing path test'}
            foreach($i in 20..22){if($walk -notmatch "TRIAL Vale stair contact $i"){throw "Missing stair contact $i"}}
        }
    }
    'PASS village well assets, SVGs, 21- and 29-stop routes, cottage path and stairs'
}
"PASS report at $(git rev-parse --short HEAD), $($media.Count) media, $($frames.Count) ultrawide views, mesh sources and imports, route and scale checks"
