# Eldermere The Accursed

- Work on the Windows Unreal Engine 5.9 C++ ARPG in `main`. The owner has requested a minimal starting project while the new design package is prepared.
- Use [the roadmap](Docs/Roadmap.md) for current scope. Preserve the original gothic dark fantasy identity. Confirm camera, movement, combat, progression and other design changes against the incoming ARPG handover before implementing them.
- Treat `archive/first-person` at `baed84a8920b0d2df394eca23cc3c3681b7e2a3f` as the preserved reference for earlier work. Leave the branch intact. Never merge the entire prototype into main.
- Review approved GDD and content packages on that branch before migrating related content. Check for superseding ARPG decisions with the owner. Preserve licensed asset provenance, editable source, dependencies and tests when porting an asset or system.
- Prioritise single-player playability. Keep authority and presentation separate. Prefer modular C++ gameplay code with designer-facing Blueprint settings. Use original or properly licensed assets.
- Compile meaningful C++ changes, run relevant checks and record the actual commands, limitations and results in [the development log](Docs/DevelopmentLog.md). Update documentation as the project develops.
- Keep generated folders, credentials, local saves and personal settings out of Git. Preserve local work. Obtain approval for major creative decisions, paid dependencies and destructive repository operations.
