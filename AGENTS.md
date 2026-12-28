# Eldermere The Accursed

- Keep `main` as the Windows Unreal Engine 5.9 C++ ARPG baseline. Review incoming designs separately from the isolated playable prototype.
- Use [the roadmap](Docs/Roadmap.md) for current scope. Treat [Docs/GameDesign](Docs/GameDesign/) on `main` as the incoming design source. Read each revised package in full, compare it with the [requirements index](Docs/RequirementsIndex.md) and compatible archived designs, then record precedence, open decisions and evidence. Preserve the supplied files.
- Follow [Magic Resource Revision v1.1](Docs/GameDesign/magic_resource_revision/README.md) for resources and introductory acquisition. Each bond learns exactly one dungeon spell. The three proposed starters and revised puzzles need approval. Keep practice grants separate. Design handovers do not authorise implementation, balancing or phase advancement.
- Treat `archive/first-person` at `baed84a8920b0d2df394eca23cc3c3681b7e2a3f` as the preserved reference for earlier work. Leave the branch intact. Never merge the entire prototype into main.
- Review approved GDD and content packages on that branch before migrating related content. Check for superseding ARPG decisions with the owner. Preserve licensed asset provenance, editable source, dependencies and tests when porting an asset or system.
- Prioritise single-player playability. Keep authority and presentation separate. Prefer modular C++ gameplay code with designer-facing Blueprint settings. Use original or properly licensed assets.
- Compile meaningful C++ changes, run relevant checks and record the actual commands, limitations and results in [the development log](Docs/DevelopmentLog.md). Update documentation as the project develops.
- Keep generated folders, credentials, local saves and personal settings out of Git. Preserve local work. Obtain approval for major creative decisions, paid dependencies and destructive repository operations.
