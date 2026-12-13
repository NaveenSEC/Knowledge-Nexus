"""Step 16 - Agentic workflows: three patterns for combining LLM calls with code.

1. Prompt chaining     - break a task into fixed steps (outline -> draft)
2. Routing             - classify the request, send it to a specialist prompt
3. Evaluator-optimizer - draft, critique, revise until the critic says PASS
(The course's project 07 shows a full multi-agent team; these are the building blocks.)
"""
import json

from llm import ask, chat

# 1. Prompt chaining -------------------------------------------------------------
topic = "why UDS 0x29 is safer than 0x27"
outline = ask(f"Write a 3-point outline about {topic}. Points only.")
draft = ask(f"Write one short paragraph per point of this outline:\n{outline}")
print("=== 1. Chaining ===\nOutline:\n" + outline + "\n\nDraft:\n" + draft)

# 2. Routing ---------------------------------------------------------------------
SPECIALISTS = {
    "crypto": "You are a cryptography expert. Answer precisely in 2 sentences.",
    "automotive": "You are an automotive diagnostics (UDS, ECU) expert. Answer in 2 sentences.",
    "other": "You are a helpful assistant. Answer in 2 sentences.",
}
for question in ["What does AES-CMAC provide?", "What does service 0x31 do?", "Suggest a weekend hobby."]:
    raw = chat([{"role": "system", "content": 'Classify the question. Reply ONLY with JSON: {"route": "crypto|automotive|other"}'},
                {"role": "user", "content": question}], temperature=0, json_mode=True)
    route = json.loads(raw).get("route", "other")
    route = route if route in SPECIALISTS else "other"
    print(f"\n=== 2. Routing === [{route}] {question}\n{ask(question, system=SPECIALISTS[route])}")

# 3. Evaluator-optimizer --------------------------------------------------------
task = "Explain secure boot to a new engineer in at most 60 words, mentioning the root of trust."
text = ask(task)
for round_ in range(1, 4):
    verdict = ask(f"Task: {task}\n\nAnswer:\n{text}\n\nDoes the answer fully meet the task (length, content)? "
                  "Reply PASS, or FAIL: <what to fix>.", temperature=0)
    print(f"\n=== 3. Evaluator round {round_} === {verdict.strip()[:120]}")
    if verdict.strip().upper().startswith("PASS"):
        break
    text = ask(f"Task: {task}\nPrevious answer:\n{text}\nFeedback: {verdict}\nWrite the improved answer.")
print("\nFinal:\n" + text)
