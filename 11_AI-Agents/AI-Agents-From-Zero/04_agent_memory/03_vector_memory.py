"""How semantic (vector) memory finds things by MEANING, not exact words."""
from memory import VectorMemory

memory = VectorMemory(top_k=3)
facts = [
    "My supervisor is Dr. Rao and we meet on Thursdays.",
    "I am allergic to peanuts.",
    "My laptop is a ThinkPad running Windows 11.",
    "I play badminton on weekends.",
    "My thesis is about attacks on multi-agent systems.",
    "My sister lives in Chennai.",
]
for f in facts:
    memory.add("user", f)

print(f"One embedding has {len(memory.items[0][1])} numbers.\n")

for query in ["What food should I avoid?", "What sport do I do?", "Who guides my research?"]:
    print(f"Query: {query}")
    for score, text in memory.search(query):
        print(f"   {score:.2f}  {text}")
    print()
