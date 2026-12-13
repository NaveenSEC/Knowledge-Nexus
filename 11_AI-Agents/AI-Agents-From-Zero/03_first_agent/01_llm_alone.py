"""Why agents need tools: a plain LLM guesses at maths and cannot see your data."""
from llm import ask
from tools import calculator

question = "What is 48213 * 9177? Reply with the number only."
print("LLM alone says :", ask(question, temperature=0).strip())
print("Correct answer :", calculator("48213 * 9177"))

print("\nLLM alone, asked about your private notes:")
print(ask("When is my supervisor meeting?", temperature=0))
