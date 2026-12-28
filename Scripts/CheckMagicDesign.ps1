# Design consistency only. No Unreal gameplay or resource grants.
param([string]$Handover='C:/WarlockStory_Handover')
$ErrorActionPreference='Stop'
Set-Location (Split-Path $PSScriptRoot)
$pkg='magic_resource_revision'
$source=Join-Path $Handover 'magic_system'
$docs=Get-ChildItem $pkg -Filter '*.md'
foreach($f in $docs){
    if((Get-FileHash $f.FullName).Hash -ne (Get-FileHash "$Handover/$pkg/$($f.Name)").Hash){throw "Revision differs $f"}
}
function Read-DesignLines($p){(Get-Content -LiteralPath $p -Raw).Replace([char]0x2019,[char]39) -split '\r?\n'}
$local=Read-DesignLines 'Docs/MagicSystem.md'
$roles=@('Generator','Spender','Utility','Summoning','Recovery')
$names=@{}
$localRows=@($local|Where-Object {$_ -match '^\| (Void|Gravity|Necromancy|Shadow|Blood|Soul) \|'})
$entries=foreach($row in $localRows){
    foreach($field in $row.Split('|')[2..6]){
        $field.Trim() -split ', ' |Where-Object {$_ -ne '—'}
    }
}
if($entries.Count -ne 42 -or @($entries|Sort-Object -Unique).Count -ne 42){throw 'Expected 42 distinct entries in project documentation'}
$school=''
foreach($line in Read-DesignLines "$pkg/SpellResourceCatalogue.md"){
    if($line -match '^## (\w+)$'){
        $school=$Matches[1]
        $original=Read-DesignLines "$source/${school}Magic.md"
        $table=@($local|Where-Object {$_.StartsWith("| $school |")})
        if($table.Count -ne 1){throw "School table $school"}
        $cols=$table[0].Split('|').Trim()
        continue
    }
    if($line -notmatch '^\| ([^|]+) \| (\w+)(?: \(investment\))? \|'){continue}
    $spell=$Matches[1]
    $role=$Matches[2]
    if($role -eq 'Role'){continue}
    $column=[array]::IndexOf($roles,$role)+2
    if($column -lt 2 -or ($cols[$column] -split ', ') -notcontains $spell){throw "Classification $spell"}
    if(!($original -match ('^(?:## |\| )'+[regex]::Escape($spell)+' (?:·|\|)'))){throw "Source spell $spell"}
    if($names.ContainsKey($spell)){throw "Duplicate $spell"}
    $names[$spell]=$role
}
if($names.Count -ne 42){throw 'Expected 42 spells'}
$fusions=@(Read-DesignLines "$source/SpellFusion.md"|Where-Object {$_ -match '^\| [^|]+ \| [^|]+ \+ [^|]+ \|'})
$revision=Read-DesignLines "$pkg/Integration.md"
$generatorPairs=@()
foreach($list in @($revision,$local)){
    if(@($list | Where-Object {$_ -match '^\| [^|]+ \| [^|]+ \+ [^|]+ \|'}).Count -ne 6){throw 'Unexpected fusion list'}
}
$npc=Read-DesignLines "$source/ConventionalMagic.md"
$npcRows=@($npc|Where-Object {$_ -match '^\| [^|]+ \| [^|]+ \| (Instant|Charged|Sustained) \|'})
if($npcRows.Count -ne 21){throw 'Expected 21 NPC spells'}
$entity=Read-DesignLines "$source/EntityAbilities.md"
foreach($bond in 'Unbound Void','Withered King','Crimson Sovereign'){
    $ultimates=@($entity|Where-Object {$_.StartsWith("| $bond |")})
    $line=@($revision|Where-Object {$_.StartsWith("- ${bond}:")})
    if($ultimates.Count -ne 3 -or $line.Count -ne 1){throw "Ultimate list $bond"}
    foreach($u in $ultimates){if(!$line[0].Contains($u.Split('|')[2].Trim())){throw "Ultimate mismatch $u"}}
}
foreach($passive in 'Void Hunger',"Death's Servant",'Forbidden Vitality'){
    foreach($list in @($revision,$local,$entity)){
        if(!($list -match [regex]::Escape($passive))){throw "Missing passive $passive"}
    }
}
foreach($row in $fusions){
    $cells=$row.Split('|').Trim()
    $pair="| $($cells[1]) | $($cells[2]) |"
    foreach($list in @($revision,$local)){
        if(@($list | Where-Object {$_.StartsWith($pair)}).Count -ne 1){throw "Fusion $pair"}
    }
    foreach($spell in ($cells[2] -split ' \+ ')){
        if(!$names.ContainsKey($spell)){throw "Unknown input $spell"}
        if($names[$spell] -eq 'Generator'){$generatorPairs+=$cells[1]}
    }
}
if($fusions.Count -ne 6 -or ($generatorPairs -join ',') -ne "Oblivion's Remains"){throw 'Fusion classification'}
"PASS $($docs.Count) source hashes, $($names.Count) unique standards by school and role, 21 NPC rows, 9 ultimates, 3 passive names, six matching pairs, one generator pair. Design only."
