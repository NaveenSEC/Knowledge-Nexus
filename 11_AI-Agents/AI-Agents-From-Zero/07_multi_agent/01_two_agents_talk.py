"""The simplest multi-agent system: two agents with different roles talk.

Each agent only sees the other's last message. Their 'conversation' is just
our code passing text back and forth.
"""
from team import LLMAgent

optimist = LLMAgent("Optimist", "You believe AI agents will make research much faster. "
                    "Reply in 2 sentences and respond to the other person's point.")
skeptic = LLMAgent("Skeptic", "You worry about the security risks of AI agents. "
                   "Reply in 2 sentences and respond to the other person's point.")

message = "Should PhD students let AI agents read and answer their email?"
print("Question:", message)
speaker, listener = optimist, skeptic
for turn in range(4):
    message = speaker.respond(message)
    print(f"\n{speaker.name}: {message}")
    speaker, listener = listener, speaker
