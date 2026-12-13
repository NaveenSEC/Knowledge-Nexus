"""Step 15 - MCP client: start the server, list its tools, call them."""
import asyncio
import sys
from pathlib import Path

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

SERVER = StdioServerParameters(command=sys.executable, args=[str(Path(__file__).with_name("15_mcp_server.py"))])


def text_of(result):
    return "\n".join(getattr(c, "text", str(c)) for c in result.content)


async def main():
    async with stdio_client(SERVER) as (read, write):
        async with ClientSession(read, write) as session:
            await session.initialize()
            tools = await session.list_tools()
            print("Tools offered by the server:")
            for t in tools.tools:
                print(f"  - {t.name}: {t.description}")
            print("\nlist_topics ->", text_of(await session.call_tool("list_topics", {})))
            found = await session.call_tool("search_notes", {"query": "secure boot"})
            print("\nsearch_notes('secure boot') ->\n" + text_of(found))


asyncio.run(main())
