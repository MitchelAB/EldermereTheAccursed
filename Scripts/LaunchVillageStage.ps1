# Development Editor only. Never read or change an existing campaign.
param(
    [ValidateSet('Work','Escort','Scene','Flee','Fall')]
    [string]$Stage = 'Scene',
    [string]$Profession = 'Farmer',
    [ValidateSet('WitheredKing','UnboundVoid','CrimsonSovereign')]
    [string]$Bond = 'WitheredKing',
    [switch]$PreviewOnly
)
$ErrorActionPreference = 'Stop'
$Stage = (Get-Culture).TextInfo.ToTitleCase($Stage.ToLowerInvariant())
$root = Split-Path -Parent $PSScriptRoot
$editor = 'F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$rows = @(Get-Content -LiteralPath "$root\Config\DefaultGame.ini" |
    Where-Object { $_ -match '^\+Routes=\w+,\w+,\w+,\w+$' -and $_.Split(',')[0] -ceq "+Routes=$Profession" })
if ($rows.Count -ne 1) { throw 'Expected one configured profession.' }
$village = $rows[0].Split(',')[1]
$spells = @{ WitheredKing='SoulStrike'; UnboundVoid='VoidBolt'; CrimsonSovereign='BloodLance' }
$bondKey = $spells.Keys | Where-Object { $_ -eq $Bond }
$gates = @("Intro.Profession.$Profession")
if ($Stage -ne 'Work') { $gates += 'Intro.DayWork','Intro.HelpAccepted' }
if ($Stage -in 'Flee','Fall') { $gates += 'Intro.Manifested' }
$record = [ordered]@{
    version=3; campaignId=[guid]::NewGuid().ToString('N').ToUpperInvariant()
    characterName='Stage Rehearsal'; entityId=$bondKey; selectedSpell=$spells[$bondKey]
    corruption=0; equippedConduit=''; conduits=@(); storyGates=$gates
}
$map = "/Game/WarlockStory/Dev/Villages/L_Intro_${village}?DungeonRehearsalSlot=0"
if (!(Test-Path -LiteralPath "$root\Content\WarlockStory\Dev\Villages\L_Intro_$village.umap")) { throw 'Missing village map.' }
if ($PreviewOnly) { return [pscustomobject]@{ Map=$map; Record=$record } }
if (!(Test-Path -LiteralPath $editor)) { throw 'Unreal Editor 5.9 is required.' }
$run = [guid]::NewGuid().ToString('N').ToUpperInvariant()
$profile = New-Item -ItemType Directory -Path "$root\Saved\Automation\CampaignProfiles\$run"
$record | ConvertTo-Json -Depth 5 | Out-File -LiteralPath "$profile\Campaign1.sav" -Encoding utf8 -NoClobber
Start-Process -FilePath $editor -ArgumentList @(
    ('"' + $root + '\WarlockStory.uproject"'), $map, '-game', '-windowed', '-ResX=1920', '-ResY=1080',
    "-WarlockCampaignTestRun=$run", '-WarlockChapterRehearsal', '-WarlockVillages',
    '-VillageDebug', "-IntroStart=$Stage",
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
)
