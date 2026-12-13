"""Shared RAG (retrieval-augmented generation) over the Markdown files in this repository."""
import json
import re
from pathlib import Path

import numpy as np

from llm import chat, embed

REPO = Path(__file__).resolve().parents[2]
INDEX = Path(__file__).parent / "rag_index.json"


def chunks(max_chars=900):
    for path in sorted(REPO.rglob("*.md")):
        if ".git" in path.parts or "LLM-Engineering-Path" in path.parts:
            continue
        for part in re.split(r"\n(?=#{1,4} )", path.read_text(errors="ignore")):
            part = part.strip()
            for i in range(0, len(part), max_chars):
                piece = part[i:i + max_chars]
                if len(piece) > 80:
                    yield {"source": str(path.relative_to(REPO)), "text": piece}


def build_index():
    items = list(chunks())
    vecs = []
    for i in range(0, len(items), 32):
        vecs += embed([c["text"] for c in items[i:i + 32]])
    INDEX.write_text(json.dumps({"items": items, "vectors": vecs}))
    return len(items)


def retrieve(question, k=4):
    if not INDEX.exists():
        build_index()
    data = json.loads(INDEX.read_text())
    m = np.array(data["vectors"]); m /= np.linalg.norm(m, axis=1, keepdims=True)
    q = np.array(embed(question)[0]); q /= np.linalg.norm(q)
    best = np.argsort(-(m @ q))[:k]
    return [data["items"][i] for i in best]


def answer(question, k=4):
    hits = retrieve(question, k)
    context = "\n\n".join(f"[{i + 1}] ({h['source']})\n{h['text']}" for i, h in enumerate(hits))
    reply = chat([
        {"role": "system", "content": "Answer only from the numbered context. Cite sources like [1]. "
                                      "If the context does not contain the answer, say you don't know."},
        {"role": "user", "content": f"Context:\n{context}\n\nQuestion: {question}"}])
    return reply, hits
