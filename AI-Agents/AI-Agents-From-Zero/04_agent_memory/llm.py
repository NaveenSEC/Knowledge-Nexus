"""A tiny helper so every script talks to the local model the same way."""
import ollama

MODEL = "llama3.2"      # change here to try another model, e.g. "qwen2.5:3b"


def chat(messages, temperature=0.7, json_mode=False):
    """Send a list of messages, get the model's reply as text."""
    response = ollama.chat(
        model=MODEL,
        messages=messages,
        options={"temperature": temperature},
        format="json" if json_mode else None,
    )
    return response["message"]["content"]


def ask(prompt, system=None, temperature=0.7):
    """One question in, one answer out."""
    messages = []
    if system:
        messages.append({"role": "system", "content": system})
    messages.append({"role": "user", "content": prompt})
    return chat(messages, temperature)


EMBED_MODEL = "nomic-embed-text"     # a small model that turns text into numbers


def embed(text):
    """Turn text into a vector (a list of numbers) that captures its meaning."""
    return ollama.embed(model=EMBED_MODEL, input=text)["embeddings"][0]
