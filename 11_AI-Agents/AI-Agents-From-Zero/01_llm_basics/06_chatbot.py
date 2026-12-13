"""A chatbot with memory of the conversation.

Important: the model itself remembers NOTHING between calls.
We create "memory" by sending the whole conversation every time.
Type 'quit' to stop, 'forget' to clear the history.
"""
from llm import chat

SYSTEM = {"role": "system", "content": "You are a friendly, concise tutor."}
history = []

while True:
    user = input("\nYou: ").strip()
    if user.lower() == "quit":
        break
    if user.lower() == "forget":
        history = []
        print("(history cleared - ask it your name now)")
        continue
    history.append({"role": "user", "content": user})
    reply = chat([SYSTEM] + history)
    history.append({"role": "assistant", "content": reply})
    print("Bot:", reply)
    print(f"(messages sent this turn: {len(history)})")
