"""Check that Ollama is running and the model is downloaded."""
import ollama

from llm import MODEL

try:
    installed = [m.model for m in ollama.list().models]
except Exception as error:
    print("Cannot reach Ollama. Is the Ollama app running? (look for the llama icon)")
    print("Details:", error)
    raise SystemExit(1)

print("Models on this computer:", installed or "none")
if any(name.split(":")[0] == MODEL.split(":")[0] for name in installed):
    print(f"OK: '{MODEL}' is installed. You are ready.")
else:
    print(f"Missing: run   ollama pull {MODEL}   in a terminal, then try again.")
