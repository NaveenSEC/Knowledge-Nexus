"""A chat agent that can be given any memory from memory.py."""
from llm import chat

SYSTEM = ("You are a helpful assistant. Answer in at most 2 sentences. "
          "If you do not know something about the user, say so honestly.")


class ChatAgent:
    def __init__(self, memory):
        self.memory = memory
        self.last_prompt_size = 0

    def reply(self, user_text):
        messages = ([{"role": "system", "content": SYSTEM}]
                    + self.memory.messages(user_text)
                    + [{"role": "user", "content": user_text}])
        self.last_prompt_size = sum(len(m["content"]) for m in messages)
        answer = chat(messages, temperature=0)
        self.memory.add("user", user_text)
        self.memory.add("assistant", answer)
        return answer
