"""The system prompt sets the model's role and rules.

Same question, three different system prompts, three different answers.
This is the main way you will "program" agents later.
"""
from llm import ask

question = "What is a firewall?"
personas = {
    "teacher for a 10-year-old": "You explain things to a 10-year-old using a simple analogy. Max 3 sentences.",
    "security expert": "You are a senior network security engineer. Be precise and technical. Max 3 sentences.",
    "pirate": "You always talk like a pirate. Max 3 sentences.",
}

for label, system in personas.items():
    print(f"\n=== {label} ===")
    print(ask(question, system=system))
