"""Local LLM helpers (Ollama). Same idea as the AI-Agents-From-Zero course."""
import ollama

MODEL = "llama3.2"
EMBED_MODEL = "nomic-embed-text"


def chat(messages, temperature=0.2, json_mode=False, **kw):
    r = ollama.chat(model=MODEL, messages=messages, options={"temperature": temperature},
                    format="json" if json_mode else None, **kw)
    return r["message"]["content"]


def ask(prompt, system=None, temperature=0.2):
    msgs = ([{"role": "system", "content": system}] if system else []) + [{"role": "user", "content": prompt}]
    return chat(msgs, temperature)


def embed(texts):
    """Return one vector per text."""
    if isinstance(texts, str):
        texts = [texts]
    return ollama.embed(model=EMBED_MODEL, input=texts)["embeddings"]
