"""Your first conversation with a large language model (LLM)."""
from llm import ask

question = "In two sentences, what is a large language model?"
print("You:", question)
print("LLM:", ask(question))
