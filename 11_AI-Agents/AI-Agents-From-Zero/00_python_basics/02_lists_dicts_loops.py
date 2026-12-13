# A list holds many values in order.
tools = ["calculator", "search", "email"]
print("First tool:", tools[0])        # counting starts at 0
tools.append("calendar")              # add to the end
print("All tools:", tools, "count:", len(tools))

# A dictionary maps keys to values. LLM chat messages are dictionaries!
message = {"role": "user", "content": "What is 2 + 2?"}
print("Role:", message["role"])
print("Content:", message["content"])

# A list of dictionaries = a conversation
conversation = [
    {"role": "user", "content": "Hi"},
    {"role": "assistant", "content": "Hello! How can I help?"},
]

# A for-loop repeats code for each item
for msg in conversation:
    print(f"{msg['role']:>9}: {msg['content']}")

# if / elif / else make decisions
for score in [0.95, 0.6, 0.2]:
    if score > 0.9:
        verdict = "excellent"
    elif score > 0.5:
        verdict = "ok"
    else:
        verdict = "poor"
    print(score, "->", verdict)

# A while-loop repeats until a condition is False
steps = 0
while steps < 3:
    steps += 1
    print("step", steps)
