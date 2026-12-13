"""Copy the repository's notes into _site_src/ so MkDocs can build the website.

Images pasted into GitHub (github.com/user-attachments links) only load on
github.com, so on the website each one is replaced by a link to the page on GitHub.
Save images as files in the repo to show them on the website.

The repository root holds the real content; MkDocs needs it inside a separate
folder. Run from the repository root:  python 100_website/prepare.py
"""
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REPO_URL = "https://github.com/naveenkumar-balasubramanian/Knowledge-Nexus/blob/main/"
# GitHub alert boxes ("> [!WARNING]" ...) -> Material admonitions, so they keep their colour on the website
ALERT = re.compile(r"^> \[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION)\][ \t]*\n((?:>.*(?:\n|$))+)", re.M)
ALERT_TYPE = {"NOTE": "note", "TIP": "tip", "IMPORTANT": "info", "WARNING": "warning", "CAUTION": "danger"}


def alert_to_admonition(m):
    body = [re.sub(r"^> ?", "", line) for line in m.group(2).rstrip("\n").split("\n")]
    title = m.group(1).title()
    t = re.match(r"\*\*(.+?)[.:]?\*\*\s*", body[0]) if body else None
    if t:                                   # a leading **Bold title.** becomes the box title
        title, body[0] = t.group(1), body[0][t.end():]
    inner = "\n".join(("    " + line) if line.strip() else "" for line in body)
    return f'!!! {ALERT_TYPE[m.group(1)]} "{title}"\n\n{inner}\n'


PASTED_IMAGE = re.compile(r'<img\b[^>]*src="https://github\.com/user-attachments/[^"]*"[^>]*>')
OUT = ROOT / "_site_src"
SKIP = {".git", ".github", ".vscode", "100_website", "_site_src", "site", "mkdocs.yml",
        "__pycache__", ".venv", "venv", "build", "node_modules"}

if OUT.exists():
    shutil.rmtree(OUT)
shutil.copytree(ROOT, OUT, ignore=lambda d, names: [n for n in names if n in SKIP])
for item in (ROOT / "100_website" / "pages").iterdir():   # site-only pages, e.g. the home page
    dest = OUT / item.name
    if item.is_dir():
        shutil.copytree(item, dest, dirs_exist_ok=True)
    else:
        shutil.copy2(item, dest)
for page in OUT.rglob("*.md"):
    text = page.read_text(encoding="utf-8")
    if ALERT.search(text):
        text = ALERT.sub(alert_to_admonition, text)
        page.write_text(text, encoding="utf-8")
    if PASTED_IMAGE.search(text):
        source = REPO_URL + page.relative_to(OUT).as_posix().replace(" ", "%20")
        note = f"[:material-image-outline: View this image on GitHub]({source})"
        page.write_text(PASTED_IMAGE.sub(note, text), encoding="utf-8")

print(f"Prepared {sum(1 for _ in OUT.rglob('*.md'))} pages in {OUT.name}/")
