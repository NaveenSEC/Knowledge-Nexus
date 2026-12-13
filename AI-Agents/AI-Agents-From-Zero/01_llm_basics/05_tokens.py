"""Tokens: the units an LLM reads and writes.

Models do not see words, they see tokens (roughly 3/4 of a word each).
Every model has a context window: a maximum number of tokens it can
read at once. Longer prompts are slower and eventually do not fit.
"""
import ollama

from llm import MODEL

for text in ["Hi", "Explain transformers in one paragraph.", "word " * 200]:
    r = ollama.chat(model=MODEL, messages=[{"role": "user", "content": text}],
                    options={"num_predict": 30})        # cap the reply at 30 tokens
    seconds = r["total_duration"] / 1e9
    print(f"prompt chars={len(text):5d}  prompt tokens={r['prompt_eval_count']:5d}  "
          f"reply tokens={r['eval_count']:3d}  time={seconds:5.1f}s")
