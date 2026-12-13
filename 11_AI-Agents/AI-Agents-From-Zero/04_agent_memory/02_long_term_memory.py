"""Long-term memory survives restarts. Run this script TWICE.

1st run: you tell the agent about yourself; facts are saved to user_facts.json.
2nd run: a brand-new agent (new process!) still knows them.
Delete user_facts.json to start over.
"""
from pathlib import Path

from chat_agent import ChatAgent
from memory import LongTermMemory

store = Path(__file__).parent / "user_facts.json"
first_run = not store.exists()
agent = ChatAgent(LongTermMemory(store))

if first_run:
    print("First run: teaching the agent about you.")
    for line in ["My name is Priya and I live in Bengaluru.",
                 "I prefer short answers and I drink green tea."]:
        print("You:", line)
        print("Agent:", agent.reply(line))
    print(f"\nSaved facts: {agent.memory.facts}")
    print("Now run this script again.")
else:
    print(f"Second run: loaded {len(agent.memory.facts)} facts from {store.name}")
    question = "What do you know about me? Where do I live and what do I drink?"
    print("You:", question)
    print("Agent:", agent.reply(question))
