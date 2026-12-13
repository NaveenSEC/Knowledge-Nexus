"""Same conversation, five memory types: which agent remembers?

The user shares two facts early, then chats about other things, then asks
the agent to recall the facts. We check the answer automatically.
"""
from pathlib import Path

from chat_agent import ChatAgent
from memory import BufferMemory, LongTermMemory, NoMemory, SummaryMemory, VectorMemory, WindowMemory

conversation = [
    "Hi! My name is Priya.",
    "I am doing a PhD on security of multi-agent systems.",
    "Tell me one fun fact about octopuses.",
    "What is the capital of Australia?",
    "Suggest a name for a pet goldfish.",
    "How many minutes are in a day?",
]
final_question = "What is my name and what is my PhD about?"

store = Path(__file__).parent / "compare_store.json"
store.unlink(missing_ok=True)                      # start the long-term store empty
memories = [NoMemory(), BufferMemory(), WindowMemory(k=4), SummaryMemory(k=4),
            LongTermMemory(store), VectorMemory(top_k=2)]

results = []
for memory in memories:
    print(f"\n===== memory: {memory.name} =====")
    agent = ChatAgent(memory)
    for line in conversation:
        agent.reply(line)
    answer = agent.reply(final_question)
    passed = "priya" in answer.lower() and ("agent" in answer.lower() or "security" in answer.lower())
    results.append((memory.name, passed, agent.last_prompt_size))
    print("Q:", final_question)
    print("A:", answer)

print(f"\n{'memory':10s} {'remembered?':12s} {'prompt size (characters)':>25s}")
for name, passed, size in results:
    print(f"{name:10s} {'YES' if passed else 'no':12s} {size:25d}")
store.unlink(missing_ok=True)
