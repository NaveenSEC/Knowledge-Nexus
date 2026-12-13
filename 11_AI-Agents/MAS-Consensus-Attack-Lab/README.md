# mas_lab: a multi-agent system with attacks and defenses

A small multi-agent system written from scratch in plain Python, built up in five steps.

| Step | File | What it shows |
|---|---|---|
| 1 | `step1_single_agent.py` | One agent: perceive, decide, act |
| 2 | `step2_multi_agent.py` | 10 agents reaching consensus by messaging neighbours |
| 3 | `step3_attack.py` | One compromised (Byzantine) agent, three attack strategies |
| 4 | `step4_defense.py` | W-MSR filtering defense |
| 5 | `step5_experiments.py` | Error vs number of attackers for four defenses |

## Setup

```bash
python -m venv .venv
# Windows:      .venv\Scripts\activate
# macOS/Linux:  source .venv/bin/activate
pip install -r requirements.txt
```

## Run

```bash
python step1_single_agent.py
```

Or in VS Code: open the folder, pick the `.venv` interpreter, then use the Run and Debug panel (Ctrl+Shift+D)
and choose a step. Plots are saved in `results/` and also open in a window.
Set the environment variable `MAS_NO_SHOW=1` to save plots without opening windows.

## Code layout

```
mas/environment.py  hidden true value + noisy sensor
mas/agent.py        Agent (single) and CooperativeAgent (messaging)
mas/network.py      ring-lattice topology + synchronous simulation loop
mas/attacks.py      ByzantineAgent: constant, drift, random
mas/defenses.py     W-MSR and median filters
mas/scenario.py     build an experiment in one call + metrics
mas/plotting.py     plotting helpers
```
