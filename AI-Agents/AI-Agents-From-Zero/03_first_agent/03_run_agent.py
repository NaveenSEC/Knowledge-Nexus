"""The full agent loop on three tasks. Watch THOUGHT -> ACTION -> OBSERVATION."""
from agent import Agent
from tools import TOOLS

agent = Agent(TOOLS)
tasks = [
    "What is 48213 * 9177?",
    "When and where is my supervisor meeting?",
    "How many days are left until my thesis deadline? Check my notes and today's date.",
]
for task in tasks:
    answer = agent.run(task)
    print(f"FINAL: {answer}\n" + "-" * 60)
