"""One decision, one tool call, done by hand - so you can see every piece.

1. Tell the LLM which tools exist and ask it to choose one, in JSON.
2. Our code (not the LLM!) runs the chosen function.
"""
import json

from llm import chat
from tools import TOOLS

tool_list = "\n".join(f"- {n}: {d}" for n, (_, d) in TOOLS.items())
messages = [
    {"role": "system", "content":
        f"Pick the best tool for the user's request.\nTools:\n{tool_list}\n"
        'Reply ONLY with JSON: {"tool": "<name>", "input": "<text>"}'},
    {"role": "user", "content": "What is 48213 * 9177?"},
]

raw = chat(messages, temperature=0, json_mode=True)
print("LLM decision:", raw)

decision = json.loads(raw)
function = TOOLS[decision["tool"]][0]
print("Tool result :", function(decision["input"]))
