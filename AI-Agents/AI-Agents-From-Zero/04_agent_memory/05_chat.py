"""Chat with an agent and pick its memory type yourself. Type 'quit' to stop."""
from pathlib import Path

from chat_agent import ChatAgent
from memory import BufferMemory, LongTermMemory, NoMemory, SummaryMemory, VectorMemory, WindowMemory

options = {
    "1": NoMemory, "2": BufferMemory, "3": lambda: WindowMemory(k=4),
    "4": lambda: SummaryMemory(k=4),
    "5": lambda: LongTermMemory(Path(__file__).parent / "user_facts.json"),
    "6": VectorMemory,
}
choice = input("Memory: 1 none, 2 buffer, 3 window, 4 summary, 5 long-term, 6 vector > ").strip()
agent = ChatAgent(options.get(choice, BufferMemory)())
print(f"Using '{agent.memory.name}' memory.")

while (text := input("\nYou: ").strip()).lower() != "quit":
    print("Agent:", agent.reply(text))
    print(f"(prompt size: {agent.last_prompt_size} characters)")
