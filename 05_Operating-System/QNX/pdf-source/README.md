# Source of QNX-Latest-2026.pdf

`qnx_latest_2026.html` is rendered to `../QNX-Latest-2026.pdf` with Chromium (Playwright):

```bash
python3 -c "from playwright.sync_api import sync_playwright as s; import os
with s() as p:
    b=p.chromium.launch(); g=b.new_page(); g.goto('file://'+os.path.abspath('qnx_latest_2026.html')); g.pdf(path='../QNX-Latest-2026.pdf', format='A4', print_background=True); b.close()"
```
Update the HTML (facts and sources) and re-render when QNX publishes new releases.
