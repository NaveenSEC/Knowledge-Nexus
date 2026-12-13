"""Copy the repository's notes into _site_src/ so MkDocs can build the website.

Images pasted into GitHub (github.com/user-attachments links) only load on
github.com, so on the website each one is replaced by a link to the page on GitHub.
Save images as files in the repo to show them on the website.

The repository root holds the real content; MkDocs needs it inside a separate
folder. Run from the repository root:  python website/prepare.py
"""
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REPO_URL = "https://github.com/naveenkumar-balasubramanian/Knowledge-Nexus/blob/main/"
PASTED_IMAGE = re.compile(r'<img\b[^>]*src="https://github\.com/user-attachments/[^"]*"[^>]*>')
OUT = ROOT / "_site_src"
SKIP = {".git", ".github", ".vscode", "website", "_site_src", "site", "mkdocs.yml",
        "__pycache__", ".venv", "venv", "build", "node_modules"}

if OUT.exists():
    shutil.rmtree(OUT)
shutil.copytree(ROOT, OUT, ignore=lambda d, names: [n for n in names if n in SKIP])
for item in (ROOT / "website" / "pages").iterdir():   # site-only pages, e.g. the home page
    dest = OUT / item.name
    if item.is_dir():
        shutil.copytree(item, dest, dirs_exist_ok=True)
    else:
        shutil.copy2(item, dest)
for page in OUT.rglob("*.md"):
    text = page.read_text(encoding="utf-8")
    if PASTED_IMAGE.search(text):
        source = REPO_URL + page.relative_to(OUT).as_posix().replace(" ", "%20")
        note = f"[:material-image-outline: View this image on GitHub]({source})"
        page.write_text(PASTED_IMAGE.sub(note, text), encoding="utf-8")

print(f"Prepared {sum(1 for _ in OUT.rglob('*.md'))} pages in {OUT.name}/")
