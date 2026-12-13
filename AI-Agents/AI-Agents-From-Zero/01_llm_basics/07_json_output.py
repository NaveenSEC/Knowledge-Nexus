"""Structured output: make the model answer in JSON so code can use it.

Agents depend on this: code must read the model's decision reliably.
"""
import json

from llm import chat

review = "The battery life is amazing but the screen scratches far too easily."
messages = [
    {"role": "system", "content":
        'Analyse product reviews. Reply ONLY with JSON like '
        '{"sentiment": "positive|negative|mixed", "pros": ["..."], "cons": ["..."]}'},
    {"role": "user", "content": review},
]

raw = chat(messages, temperature=0, json_mode=True)
print("Raw text from the model:\n", raw)

data = json.loads(raw)            # turn the text into a Python dictionary
print("\nSentiment:", data.get("sentiment"))
print("Pros:", data.get("pros"))
print("Cons:", data.get("cons"))
