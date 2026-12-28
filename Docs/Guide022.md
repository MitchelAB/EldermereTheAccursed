# Eldermere The Accursed · v0.2.2

## Play the two bonds

Run [Play Demo 0.2.2.cmd](../Scripts/Play%20Demo%200.2.2.cmd) after staging the Windows build. The first launch starts a separate character list. Subsequent launches use that list. Add `-Fresh` to make another isolated profile. Prior builds and profiles remain separate. Use one empty slot per bond, type a name and select Unbound Void (Page Up) or Crimson Sovereign (Page Down). Enter commits the Farmer's lifelong choice. On the character screen F12 loads the latest autosave and F11 loads the manual record made with F10. The new executable can read older Void records. Never substitute a new record into an older build.

Click the ground or hold left mouse to steer. Space dodges towards the pointer. Use the wheel to zoom, E to interact and F to read your journal. Follow the gold marker through the opening. After the fall, find the whisper and check your binding with Tab. J toggles hints, K reduces flashes and Esc opens settings when idle.

For Crimson, hold the bound starter button (default right mouse) **on an enemy**. The link follows that target, even as the pointer moves away. Use left mouse to reposition within sight and range. Release the starter or press Esc to break the link. Dodge, focus loss, the journal, pack and spellbook also interrupt. If mana runs out, keep moving while it recovers. Drain the beating growth on the gate in one uninterrupted hold. Against the stag, dodge the warning area and take advantage of recovery windows. Unbound Void keeps its own cast, seal and passive.

After the stag, claim the conduit and use Q to equip it. The rune stays dormant until the stairs. Follow the road to the resident. The countryside opens at escape. The house symbol points towards the settlement after speaking to the resident. North is world +X. Walk north past the old crypt for the central crossing, or try the winding paths east and west. These are development landscapes. Farm doors and towers are scenery. The river is crossed on bridges. No swimming, climbing, new quests, enemy spawns or named settlements are implied.

## Rules and provisional values

[Crimson playtest](GameDesign/playable_demo_v0.2/CrimsonSovereignPlaytest.md) and [exploration](GameDesign/playable_demo_v0.2/ValemereExplorationExpansion.md) extend the [previous build](Guide021.md). The campaign record remains authoritative. The two routes share the nine areas and single-phase boss. Slots, corruption and future co-op eligibility follow escape. Neither route grants a permanent second spell. The Soul Strike conduit works on both.

[DefaultGame.ini](../Config/DefaultGame.ini) holds test tuning. Sanguine Drain costs 6 mana once on acceptance, uses the ordinary 0.43 s start cadence, has no additional cooldown and reaches 10.8 m. Every 0.28 s a valid contact deals 14 damage and returns up to 1.65 health and 3.5 mana at normal strength. Overkill earns proportionally less. Health and mana stop at their maxima. The one-second 24 mana ledger also limits natural recovery of 1/s in combat and 5/s outside it. The 1.65 s living seal accepts only the dedicated puzzle channel and pays no contact benefits. Interruptions erase puzzle progress.

Forbidden Vitality adds 12% of eligible damage to healing only after committed victory. No passive healing on the boss's killing tick. The introductory route has no later hostile encounter. Post-escape high corruption permits a provisional 1.18 surge and 10% reversal chance per tick. There is no HP casting fee for Drain. Final balance, later progression, broader corruption and passive interactions remain open. The Sovereign's new lines are temporary text. The historical narration remains voiced. [BloodFlow](BloodFlow.md) covers visual and sound provenance.

## Landscape implementation

[ValeMarch.cpp](../Source/EldermereTheAccursed/Private/ValeMarch.cpp) builds a 25 × 25 lattice of 40 m sections after escape. The original map file, pre-escape rim, campaign gates and practice maps stay separate from runtime replacement. Terrain uses the study's centre formula, a half-metre centre grid and metre outer grids with aligned edges. The high outer ridge, river and architecture reduce the playable area. The 5 × 4 km regional envelope remains a plan.

The stock Procedural Mesh Component supplies triangle collision. The player starts with adjacent terrain loaded. Neighbouring sections are added incrementally within two tile steps and retired past three, with a settlement anchor retained. Recast handles local queries. Cursor orders are limited to 65 m. For the distant resident the compass gives bearing until local routing is possible. The surface map extends the existing 60 cm exploration cells without reassigning old cell indices. New wide snapshots are accepted only after escape. Player records use the existing checksum and verified rename. Older Void records without Drain mastery default to zero after checksum verification.

We selected local sections over converting the authored levels to World Partition or Landscape for this pass. Foliage uses distance culling, batched low vegetation and individual sight fades for tall objects. The geometry ring bounds loaded detail. There is no region-wide HLOD bake. Consider Landscape and World Partition for broad authored sculpting and long sight lines before committing to a larger region.

## Reproduce

See the [packaged results](Review022.md) for evidence from individual builds and the final staged executable.

From the UE 5.9 development checkout, use PowerShell. The checked-in kit does not require re-export. To regenerate in an isolated workspace, run Blender 5.3 in background mode with Scripts/MarchKit.py. Run Unreal Python commandlets for Scripts/MarchImport.py and Scripts/ValeBeyond.py with `-AllowCommandletRendering` for the latter.

```powershell
./Scripts/Build.ps1 -Package -Valemere
./Scripts/DemoTest.ps1 -Name VoidCore -Recovery
./Scripts/DemoTest.ps1 -Name BloodRoute -Crimson -Recovery
./Scripts/DemoTest.ps1 -Name BloodEasy -Crimson -Difficulty 0
./Scripts/DemoTest.ps1 -Name BloodHard -Crimson -Difficulty 2
./Scripts/DemoTest.ps1 -Name BloodArt -Crimson -Recovery -Capture -FixedCapture -Flow -Interface -Sound
./Scripts/DemoTest.ps1 -Name MarchCrossing -March
./Scripts/DemoTest.ps1 -Name Basin2 -LongMarch -Crimson
./Scripts/DemoTest.ps1 -Name MarchView -March -Capture -FixedCapture -Crimson
./Scripts/DemoTest.ps1 -Name MarchTiming -March -Crimson -Measure -Scale 75
./Scripts/VerifyVale.ps1 -RangeOnly -Label Review022
./Scripts/Stage02.ps1 -WindowsPackage Saved/BriarhavenBuild/Windows -CrimsonBuild
```

The timing run is separate from the fixed-step gallery. The five-second silent clip uses every other 40 Hz simulation frame and H.264 at 20 fps. Encode using Blender background mode with Scripts/EncodeDrain.py followed by `--` and the BloodArt profile directory. Use Scripts/GuideGallery.ps1 with `-Crimson -Frames` and that directory to collect captures. Scripts/MarchAtlas.py takes an SVG output path and optionally the path to the long packaged walk log. All profile and review output stays local.
