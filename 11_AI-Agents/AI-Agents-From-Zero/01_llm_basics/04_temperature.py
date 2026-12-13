"""Temperature controls randomness.

0.0 -> nearly the same answer every time (good for agents and tests)
1.0+ -> more varied and creative answers (good for brainstorming)
"""
from llm import ask

prompt = "Give me one creative name for an AI research lab. Reply with the name only."

for temperature in [0.0, 1.2]:
    print(f"\nTemperature {temperature}:")
    for attempt in range(3):
        print("  ", ask(prompt, temperature=temperature).strip())
