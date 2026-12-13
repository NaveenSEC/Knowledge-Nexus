# Website

The repository is published as a searchable website at
**https://naveenkumar-balasubramanian.github.io/Knowledge-Nexus/** using [MkDocs Material](https://squidfunk.github.io/mkdocs-material/).

- `pages/index.md`: the home page (edit your intro and topic cards here).
- `prepare.py`: copies the notes into `_site_src/` for MkDocs.
- `../mkdocs.yml`: site settings and the menu (`nav:`). Add a line there when you add a new page.
- `../.github/workflows/pages.yml`: builds and publishes the site on every push to `main`.

Preview on your own computer:

```
pip install mkdocs-material mdx_truly_sane_lists
python 100_website/prepare.py
mkdocs serve
```

Then open http://127.0.0.1:8000.
