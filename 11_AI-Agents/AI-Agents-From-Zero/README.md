# AI agents from zero

A hands-on course in 8 small projects, written for someone new to AI and Python.
Everything runs on a normal Windows laptop with no GPU, using a free local model through [Ollama](https://ollama.com).

| # | Project | You learn |
|---|---|---|
| 00 | [Python basics](00_python_basics/) | Variables, lists, dictionaries, functions, classes, files |
| 01 | [LLM basics](01_llm_basics/) | Prompts, system prompts, temperature, tokens, chat history, JSON output |
| 02 | [Fine-tuning](02_fine_tuning/) | Train a small model with LoRA on your CPU and compare before and after |
| 03 | [First agent](03_first_agent/) | Agent = LLM + tools + loop (ReAct) |
| 04 | [Agent memory](04_agent_memory/) | No memory, buffer, window, summary, long-term, vector and episodic memory |
| 05 | [One attack](05_one_attack/) | Indirect prompt injection, attack success rate, a first defense |
| 06 | [Many attacks](06_many_attacks/) | 5 attacks x 6 defenses, results matrix |
| 07 | [Multi-agent system](07_multi_agent/) | A 4-agent team, a poisoned source, a compromised agent, defenses |

Slides that tell the whole story: [docs/AI_agents_course.pptx](docs/AI_agents_course.pptx)

## Setup (once)

1. Install Python 3.11+ (tick "Add python.exe to PATH"), VS Code with the Python extension, and Ollama.
2. Download the models:
   ```
   ollama pull llama3.2
   ollama pull nomic-embed-text
   ```
3. Open this `ai-agents` folder in VS Code, open a terminal and run:
   ```
   python -m venv .venv
   .venv\Scripts\activate
   pip install -r requirements.txt
   ```
4. Run `01_llm_basics/00_check_setup.py`.

Project 02 needs extra packages; see its README.

## Running a script

Open the file in VS Code and press the Run button (triangle, top right).
Scripts run from their own folder, so each project folder is self-contained.

## Safety note

All attacks run against a fake workspace inside Python. The "secret" is a made-up canary value,
and the attacker addresses use the reserved `.example` domain, so nothing leaves your computer.
