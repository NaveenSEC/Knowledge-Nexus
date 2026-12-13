"""Step 15 - MCP server: expose your notes as tools any MCP client can use.

MCP (Model Context Protocol) is a standard way to plug tools and data into AI apps
(Claude Desktop, IDEs, agents). Test with:  python 15_mcp_client.py
"""
from pathlib import Path

from mcp.server.mcpserver import MCPServer

REPO = Path(__file__).resolve().parents[2]
server = MCPServer("knowledge-nexus")


@server.tool()
def list_topics() -> list[str]:
    """List the top-level areas of the Knowledge Nexus repository."""
    return sorted(p.name for p in REPO.iterdir() if p.is_dir() and not p.name.startswith((".", "_")))


@server.tool()
def search_notes(query: str, max_results: int = 5) -> list[str]:
    """Find Markdown files whose text contains every word of the query."""
    words = query.lower().split()
    hits = []
    for path in REPO.rglob("*.md"):
        if ".git" in path.parts:
            continue
        text = path.read_text(errors="ignore").lower()
        if all(w in text for w in words):
            hits.append(str(path.relative_to(REPO)))
    return hits[:max_results]


@server.tool()
def read_note(path: str, max_chars: int = 3000) -> str:
    """Read a Markdown file from the repository (path as returned by search_notes)."""
    target = (REPO / path).resolve()
    if REPO not in target.parents or target.suffix != ".md":
        return "Only Markdown files inside the repository can be read."
    return target.read_text(errors="ignore")[:max_chars]


if __name__ == "__main__":
    server.run()          # stdio transport: the client starts this script and talks over stdin/stdout
