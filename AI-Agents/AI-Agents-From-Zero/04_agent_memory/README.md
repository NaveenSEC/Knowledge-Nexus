# 04 Agent memory

Seven memory designs behind one interface, compared on the same conversation. Also needs `ollama pull nomic-embed-text`.

| File | What it does |
|---|---|
| `memory.py` | NoMemory, Buffer, Window, Summary, LongTerm, Vector, Episodic |
| `chat_agent.py` | an agent that accepts any memory |
| `01_compare_memories.py` | which memory recalls the user's facts? |
| `02_long_term_memory.py` | run twice: memory survives restarts |
| `03_vector_memory.py` | search by meaning with embeddings |
| `04_episodic_memory.py` | learning from past tasks |
| `05_chat.py` | chat and pick a memory type |

Run scripts in number order. The full walkthrough is in the course guide and slides.
