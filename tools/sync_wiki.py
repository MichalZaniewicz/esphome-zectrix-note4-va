"""Mirror docs/ into the GitHub wiki.

docs/ is the source (reviewed in pull requests, versioned with the code); the
wiki is a copy for people who look there first. This script turns each page
into a wiki page, rewrites the links (page to page, page to repo file, images
to raw files on main) and writes the sidebar and footer.

    git clone https://github.com/MichalZaniewicz/esphome-zectrix-note4-va.wiki.git ../wiki
    python tools/sync_wiki.py ../wiki
    cd ../wiki && git add -A && git commit -m "Sync from docs/" && git push

Run it after a docs/ change has been merged to main (images are linked from main).
"""
import re
import sys
from pathlib import Path

REPO = "MichalZaniewicz/esphome-zectrix-note4-va"
BLOB = f"https://github.com/{REPO}/blob/main/"
TREE = f"https://github.com/{REPO}/tree/main/"
RAW = f"https://raw.githubusercontent.com/{REPO}/main/"

# docs file -> wiki page name, in sidebar order
PAGES = {
    "README.md": "Home",
    "installation.md": "Installation",
    "blueprints.md": "Blueprints",
    "screens.md": "Screens-and-buttons",
    "power.md": "Battery-and-power",
    "troubleshooting.md": "Troubleshooting",
    "architecture.md": "Architecture",
    "HARDWARE.md": "Hardware-notes",
}
TITLES = {
    "Home": "Home",
    "Installation": "Installation",
    "Blueprints": "Blueprints",
    "Screens-and-buttons": "Screens and buttons",
    "Battery-and-power": "Battery and power",
    "Troubleshooting": "Troubleshooting",
    "Architecture": "Architecture",
    "Hardware-notes": "Hardware notes",
}

DOCS = Path(__file__).resolve().parent.parent / "docs"


def target(link: str) -> str:
    """Rewrite one relative link from a docs/ page for the wiki."""
    if re.match(r"^[a-z]+://|^#|^mailto:", link):
        return link
    path, _, anchor = link.partition("#")
    anchor = "#" + anchor if anchor else ""
    if path in PAGES:
        return PAGES[path] + anchor
    resolved = (DOCS / path).resolve()
    try:
        rel = resolved.relative_to(DOCS.parent).as_posix()
    except ValueError:
        return link
    if rel.startswith("docs/media/"):
        return RAW + rel
    return (TREE if resolved.is_dir() else BLOB) + rel + anchor


def convert(text: str) -> str:
    # Markdown links and images: [text](link) / ![alt](link)
    text = re.sub(r"(!?\[[^\]]*\])\(([^)\s]+)\)", lambda m: f"{m.group(1)}({target(m.group(2))})", text)
    # HTML src/href attributes
    text = re.sub(r'\b(src|href)="([^"]+)"', lambda m: f'{m.group(1)}="{target(m.group(2))}"', text)
    return text


def main() -> None:
    wiki = Path(sys.argv[1])
    if not (wiki / ".git").exists():
        sys.exit(f"{wiki} is not a clone of the wiki repo")
    for src, page in PAGES.items():
        text = (DOCS / src).read_text(encoding="utf-8")
        # The wiki prints the page name as the title: drop the page's own H1.
        text = re.sub(r"\A# [^\n]*\n+", "", text)
        if page == "Home":
            # The index gets the device and a pointer to the README.
            text = (f'<img src="{RAW}docs/media/hero@2x.png" alt="The Zectrix Note 4 showing a typed answer" width="100%">\n\n'
                    + text)
            text += (f"\nThe [README]({BLOB}README.md) has the overview: the video, the screens, the skins "
                     "and the quick start.\n")
        (wiki / f"{page}.md").write_text(convert(text), encoding="utf-8", newline="\n")
        print(f"{src:20} -> {page}.md")
    side = ["**[Home](Home)**", ""] + [f"- [{TITLES[p]}]({p})" for p in PAGES.values() if p != "Home"]
    side += ["", f"[README]({BLOB}README.md) · [Changelog]({BLOB}CHANGELOG.md)"]
    (wiki / "_Sidebar.md").write_text("\n".join(side) + "\n", encoding="utf-8", newline="\n")
    (wiki / "_Footer.md").write_text(
        f"These pages are a copy of [docs/]({TREE}docs) in the repository. "
        "To change something, open a pull request there; edits made here are overwritten.\n",
        encoding="utf-8", newline="\n")
    print("_Sidebar.md, _Footer.md")


if __name__ == "__main__":
    main()
