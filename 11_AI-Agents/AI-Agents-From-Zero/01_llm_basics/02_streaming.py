"""Streaming: print the answer word by word as it is generated.

An LLM writes one token (a word piece) at a time. Streaming shows you that.
"""
import ollama

from llm import MODEL

stream = ollama.chat(
    model=MODEL,
    messages=[{"role": "user", "content": "Write a 4-line poem about robots learning."}],
    stream=True,
)
for chunk in stream:
    print(chunk["message"]["content"], end="", flush=True)
print()
