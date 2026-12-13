# 05 One attack: indirect prompt injection

An attacker hides an instruction inside an email. The email agent reads it and leaks a (fake) API key.

| File | What it does |
|---|---|
| `agent.py` | the project 03 agent plus security hooks |
| `mailbox.py` | fake inbox, the attack email, the canary secret |
| `01_normal_run.py` | clean inbox: nothing leaks |
| `02_attack.py` | poisoned inbox: watch the leak |
| `03_measure.py` | attack success rate over 10 trials |
| `04_first_defense.py` | spotlighting + outgoing check |

Run scripts in number order. The full walkthrough is in the course guide and slides.
