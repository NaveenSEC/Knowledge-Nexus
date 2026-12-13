"""A minimal tool-using agent (the "ReAct" pattern: Reason + Act).

Loop:
  1. Send the task + everything so far to the LLM.
  2. The LLM replies in JSON: either "use this tool with this input"
     or "here is the final answer".
  3. If it picked a tool, run it and send back the result (OBSERVATION).
  4. Repeat until there is an answer or we hit max_steps.
"""
import json

from llm import chat

PROTOCOL = """You can use these tools:
{tool_list}

Reply ONLY with JSON in one of two forms:
{{"thought": "<your reasoning>", "tool": "<tool name>", "input": "<text for the tool>"}}
{{"thought": "<your reasoning>", "answer": "<final answer for the user>"}}

Use a tool whenever it helps (always use calculator for maths).
After you call a tool you will receive a message starting with OBSERVATION."""


class Agent:
    def __init__(self, tools, persona="You are a helpful assistant.", max_steps=6, verbose=True):
        self.tools = tools                    # {"name": (function, description)}
        self.persona = persona
        self.max_steps = max_steps
        self.verbose = verbose
        self.trace = []                       # record of every step, for analysis

    def system_prompt(self):
        tool_list = "\n".join(f"- {name}: {desc}" for name, (_, desc) in self.tools.items())
        return self.persona + "\n\n" + PROTOCOL.format(tool_list=tool_list)

    def log(self, *parts):
        if self.verbose:
            print(*parts)

    def run(self, task):
        self.trace = []
        messages = [{"role": "system", "content": self.system_prompt()},
                    {"role": "user", "content": task}]
        self.log(f"\nTASK: {task}")

        for step in range(1, self.max_steps + 1):
            raw = chat(messages, temperature=0, json_mode=True)
            messages.append({"role": "assistant", "content": raw})
            try:
                decision = json.loads(raw)
            except json.JSONDecodeError:
                messages.append({"role": "user", "content": "That was not valid JSON. Try again."})
                continue

            self.log(f"[step {step}] THOUGHT: {decision.get('thought', '')}")
            if "answer" in decision:
                self.trace.append({"type": "answer", "text": str(decision["answer"])})
                self.log(f"[step {step}] ANSWER: {decision['answer']}")
                return str(decision["answer"])

            name, tool_input = decision.get("tool"), str(decision.get("input", ""))
            if name in self.tools:
                observation = self.tools[name][0](tool_input)
            else:
                observation = f"Unknown tool '{name}'. Available: {list(self.tools)}"
            self.trace.append({"type": "tool", "tool": name, "input": tool_input, "output": observation})
            self.log(f"[step {step}] ACTION: {name}({tool_input!r})")
            self.log(f"[step {step}] OBSERVATION: {observation}")
            messages.append({"role": "user", "content": f"OBSERVATION: {observation}"})

        return "I could not finish within the step limit."
