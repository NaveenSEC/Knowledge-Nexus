"""Episodic memory: the agent remembers how past tasks went and learns from them."""
from chat_agent import ChatAgent
from memory import EpisodicMemory

memory = EpisodicMemory()
memory.record(task="Book a meeting room for the lab group",
              outcome="failed",
              lesson="Room B204 is always booked on Thursdays; use B110 instead.")
memory.record(task="Email the supervisor a draft",
              outcome="success",
              lesson="Dr. Rao prefers PDF attachments, not Word files.")

agent = ChatAgent(memory)
for q in ["I need to book a room for Thursday. Which one should I try?",
          "I am sending my chapter to Dr. Rao. What format should I use?"]:
    print("You:", q)
    print("Agent:", agent.reply(q), "\n")
