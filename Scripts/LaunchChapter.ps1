# Interactive local rehearsal. Persistent characters live in Saved/ChapterRehearsal.
param([string]$Editor='F:\EpicGames\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe')
$ErrorActionPreference='Stop'
$project=(Resolve-Path (Join-Path $PSScriptRoot '..\WarlockStory.uproject')).Path
if (!(Test-Path -LiteralPath $Editor)) { throw 'Provide the path to UnrealEditor.exe with -Editor.' }
Start-Process -FilePath $Editor -ArgumentList @(
    ('"'+$project+'"'), '/Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening',
    '-game','-WarlockChapterRehearsal','-WarlockAwakening','-WarlockVillages',
    '-NoSplash','-DDC=NoShared',
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
)
