"""Copy the repository's notes into _site_src/ so MkDocs can build the website.

The repository root holds the real content; MkDocs needs it inside a separate
folder. Run from the repository root:  python website/prepare.py
"""
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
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
print(f"Prepared {sum(1 for _ in OUT.rglob('*.md'))} pages in {OUT.name}/")
