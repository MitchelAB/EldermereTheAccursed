# Eldermere The Accursed

- This is the UE 5.9 single-player review snapshot on dev/arpg-combat-range. Preserve main and archive/first-person. No new implementation is authorised by this snapshot. See README.md for build and test steps.
- Run at most two subagents concurrently across the entire team. Use GPT-6.3 Astra (`gpt-6.3-astra`) with `medium` reasoning effort for every subagent.
- Use [the roadmap](Docs/Roadmap.md) for current scope. Preserve the original gothic dark fantasy identity. Follow Docs/RequirementsIndex.md and the approved conversion v1.0 in C:/WarlockStory_Handover/arpg_conversion. Use reversible, documented values for open tuning. Do not begin the campaign or Stage 7.
- Treat `archive/first-person` at `baed84a8920b0d2df394eca23cc3c3681b7e2a3f` as the preserved reference for earlier work. Leave the branch intact. Never merge the entire prototype into main.
- Review approved GDD and content packages on that branch before migrating related content. Check for superseding ARPG decisions with the owner. Preserve licensed asset provenance, editable source, dependencies and tests when porting an asset or system.
- Prioritise single-player playability. Keep authority and presentation separate. Prefer modular C++ gameplay code with designer-facing Blueprint settings. Use original or properly licensed assets.
- Compile meaningful C++ changes, run relevant checks and record the actual commands, limitations and results in [the development log](Docs/DevelopmentLog.md). Update documentation as the project develops.
- Keep generated folders, credentials, local saves and personal settings out of Git. Preserve local work. Obtain approval for major creative decisions, paid dependencies and destructive repository operations.
