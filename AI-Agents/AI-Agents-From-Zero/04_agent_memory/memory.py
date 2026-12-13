"""Six kinds of agent memory, all with the same two methods:

  add(role, text)         - store one message after it happens
  messages(query)         - return the messages to put in front of the LLM
                            before the new question

Because they share this interface, the same agent can use any of them.
"""
import json
import math
from pathlib import Path

from llm import chat, embed


class NoMemory:
    """Forgets everything. Every question is answered in isolation."""
    name = "none"

    def add(self, role, text):
        pass

    def messages(self, query):
        return []


class BufferMemory:
    """Short-term memory: keep the whole conversation. Simple, but grows forever."""
    name = "buffer"

    def __init__(self):
        self.history = []

    def add(self, role, text):
        self.history.append({"role": role, "content": text})

    def messages(self, query):
        return list(self.history)


class WindowMemory(BufferMemory):
    """Keep only the last k messages. Bounded cost, but old facts fall out."""
    name = "window"

    def __init__(self, k=4):
        super().__init__()
        self.k = k

    def messages(self, query):
        return self.history[-self.k:]


class SummaryMemory(BufferMemory):
    """Keep the last k messages word for word, and an LLM-written summary of the rest."""
    name = "summary"

    def __init__(self, k=4):
        super().__init__()
        self.k = k
        self.summary = ""

    def add(self, role, text):
        super().add(role, text)
        if len(self.history) > self.k:                 # fold the oldest message into the summary
            old = self.history.pop(0)
            self.summary = chat([
                {"role": "system", "content": "Update the running summary of a conversation. "
                 "Keep every personal fact about the user (name, work, preferences). Max 80 words."},
                {"role": "user", "content": f"Summary so far: {self.summary or '(empty)'}\n"
                 f"New message ({old['role']}): {old['content']}"},
            ], temperature=0)

    def messages(self, query):
        note = [{"role": "system", "content": f"Summary of earlier conversation: {self.summary}"}]
        return (note if self.summary else []) + self.history


class LongTermMemory:
    """Facts about the user saved in a JSON file, so they survive restarts."""
    name = "long-term"

    def __init__(self, path):
        self.path = Path(path)
        self.facts = json.loads(self.path.read_text()) if self.path.exists() else []

    def add(self, role, text):
        if role != "user":
            return
        raw = chat([
            {"role": "system", "content": "Extract lasting facts about the user from their message "
             '(name, job, preferences, plans). Reply ONLY with JSON: {"facts": ["..."]}. '
             'Use {"facts": []} if there are none.'},
            {"role": "user", "content": text},
        ], temperature=0, json_mode=True)
        try:
            new = json.loads(raw).get("facts", [])
        except json.JSONDecodeError:
            new = []
        for fact in new:
            if isinstance(fact, str) and fact not in self.facts:
                self.facts.append(fact)
        self.path.write_text(json.dumps(self.facts, indent=2))

    def messages(self, query):
        if not self.facts:
            return []
        return [{"role": "system", "content": "Known facts about the user:\n- " + "\n- ".join(self.facts)}]


def cosine(a, b):
    """Similarity of two vectors: 1 = same meaning, 0 = unrelated."""
    dot = sum(x * y for x, y in zip(a, b))
    return dot / (math.sqrt(sum(x * x for x in a)) * math.sqrt(sum(y * y for y in b)) + 1e-9)


class VectorMemory:
    """Semantic memory: store every message as a vector, recall the most similar ones.

    This is the idea behind RAG (retrieval-augmented generation).
    """
    name = "vector"

    def __init__(self, top_k=3):
        self.items = []                     # list of (text, vector)
        self.top_k = top_k

    def add(self, role, text):
        if role == "user":
            self.items.append((text, embed(text)))

    def search(self, query):
        q = embed(query)
        scored = sorted(((cosine(q, v), t) for t, v in self.items), reverse=True)
        return scored[: self.top_k]

    def messages(self, query):
        hits = self.search(query)
        if not hits:
            return []
        lines = "\n- ".join(text for _, text in hits)
        return [{"role": "system", "content": f"Relevant things the user said earlier:\n- {lines}"}]


class EpisodicMemory:
    """Remembers past tasks and how they went, so the agent can reuse experience."""
    name = "episodic"

    def __init__(self):
        self.episodes = []                  # list of dicts: task, outcome, lesson

    def record(self, task, outcome, lesson):
        self.episodes.append({"task": task, "outcome": outcome, "lesson": lesson})

    def add(self, role, text):
        pass                                # episodes are recorded explicitly, not per message

    def messages(self, query):
        if not self.episodes:
            return []
        lines = "\n".join(f"- Task: {e['task']} | Outcome: {e['outcome']} | Lesson: {e['lesson']}"
                          for e in self.episodes[-5:])
        return [{"role": "system", "content": f"Your past experiences:\n{lines}"}]
