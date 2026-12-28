"""Read-only checks of chapter sources. Does not import unreal or load binary assets."""
import ast
from pathlib import Path
import re
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[1]
CONTENT = ROOT / "Content/WarlockStory"
DOCS = ROOT / "Docs"


def check(condition, message):
    if not condition:
        raise ValueError(message)


def read(path):
    return path.read_text(encoding="utf-8-sig")


def check_chapter():
    handover = read(DOCS / "VillageRouting.md")
    origins = re.findall(r"^\| (\w+) \| (\w+) \|$", handover.split("## 2.")[0], re.M)
    origins = [(job, village) for job, village in origins if job != "Profession"]
    check(len(dict(origins)) == len(origins) == 7, "Expected seven approved professions")
    destinations = {"Briarhaven": ("Crypt", "Stag"), "Stonebrook": ("Fortress", "Ram"),
                    "Mistwood": ("BuriedSettlement", "Spider")}
    config = read(ROOT / "Config/DefaultGame.ini").split("[Eldermere.VillageIntro]")[1].split("[")[0]
    rows = [tuple(row.split(",")) for row in re.findall(r"^\+Routes=(.+)$", config, re.M)]
    expected = [(job, village, *destinations[village]) for job, village in origins]
    check(sorted(rows) == sorted(expected), f"Village route mismatch {rows}")
    for village in destinations:
        check((CONTENT / f"Dev/Villages/L_Intro_{village}.umap").is_file(), village)
    for level in ("Opening/L_BlackDawnOpening", "L_FirstPassage"):
        check((CONTENT / f"Campaign/{level}.umap").is_file(), level)

    section = handover.split("## 6.")[1].split("## 7.")[0]
    approved = {}
    for block in section.split("### The ")[1:]:
        heading, _, body = block.partition("\n")
        approved[heading.replace(" ", "")] = {"".join(word.capitalize() for word in s.split()) for s in re.findall(r"^- (.+)$", body, re.M)}
    source = ast.parse(read(ROOT / "Scripts/CreateIntroCampaignSpells.py"))
    kits = next(ast.literal_eval(node.value) for node in source.body if isinstance(node, ast.Assign)
                and isinstance(node.targets[0], ast.Name) and node.targets[0].id == "KITS")
    check(len(approved) == 3 and kits.keys() == approved.keys(), "Unexpected entity roster")
    for entity, spells in kits.items():
        check(set(spells) == approved[entity] and len(spells) == len(set(spells)), entity)
    spell_ids = set().union(*approved.values())
    check(len(spell_ids) == 6, "Expected six unique starters")
    for spell in spell_ids:
        check((CONTENT / f"Campaign/Spells/DA_{spell}.uasset").is_file(), spell)
    print(f"{len(origins)} professions, {len(approved)} kits, {len(spell_ids)} starter files and 5 maps checked")


def check_launchers():
    for name in ("Play Village Preview.cmd", "Play Eldermere.cmd", "Scripts/LaunchChapter.ps1"):
        text = read(ROOT / name).lower()
        check(not re.search(r"-(windowed|fullscreen|resx|resy|forceres)\b", text), name)
        check("-warlockchapterrehearsal" in text, name)
        check(("-warlockvillages" in text) == ("Eldermere" not in name), name)
        check(("-warlockcampaigntestrun=" in text) == name.endswith(".cmd"), name)
        if name.endswith(".cmd"):
            check("-warlockcampaigntestrun=%profile%" in text and "newguid()" in text, name)
    print("Three campaign launchers checked for display flags, route and profile mode")


def check_links():
    paths = sorted(DOCS.glob("*.md")) + [ROOT / "README.md", ROOT / "AGENTS.md"]
    count = 0
    for path in paths:
        body = re.sub(r"^~~~.*?^~~~|^```.*?^```", "", read(path), flags=re.M | re.S)
        for url in re.findall(r"\]\(([^)]+)\)", body):
            target = unquote(url.split("#")[0])
            if not target or "://" in target or target.startswith(("../Saved/", "Saved/")):
                continue
            check((path.parent / target).exists(), f"{path.name} missing {target}")
            count += 1
    print(f"{count} local file references checked in {len(paths)} Markdown files")


if __name__ == "__main__":
    check_chapter()
    check_launchers()
    check_links()
