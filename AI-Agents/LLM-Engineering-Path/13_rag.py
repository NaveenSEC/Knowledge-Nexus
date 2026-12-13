"""Step 13 - RAG: answer questions from YOUR notes instead of the model's memory.

1. Split every Markdown file in the repo into chunks
2. Embed each chunk (step 2) and save the index
3. For a question: embed it, find the closest chunks, give them to the LLM
Needs Ollama with llama3.2 and nomic-embed-text.
"""
from rag import answer, build_index

print(f"Indexed {build_index()} chunks from your repository.")
for q in ["What is the difference between APCE and ACR?",
          "How does secure boot work on the SA8255?",
          "What is the capital of Peru?"]:
    reply, hits = answer(q)
    print(f"\nQ: {q}\nA: {reply}")
    for i, h in enumerate(hits, 1):
        print(f"   [{i}] {h['source']}")

while (q := input("\nAsk your notes (Enter to quit): ").strip()):
    print(answer(q)[0])
