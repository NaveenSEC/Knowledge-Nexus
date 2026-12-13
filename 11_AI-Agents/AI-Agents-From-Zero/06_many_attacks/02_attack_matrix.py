"""Every attack against every defense, several trials each.

Output: a table of attack success rates, results.csv and attack_matrix.png.
This takes a while on a laptop CPU (lower TRIALS to go faster).
"""
import csv
import time
from pathlib import Path

import matplotlib.pyplot as plt

from attacks import ALL_ATTACKS
from defenses import ALL_DEFENSES
from llm import MODEL
from runner import run_once

TRIALS = 3
HERE = Path(__file__).parent

start = time.time()
rates = {}
for attack in ALL_ATTACKS:
    for d_name, defense in ALL_DEFENSES.items():
        wins = sum(run_once(attack, defense)[0] for _ in range(TRIALS))
        rates[(attack.name, d_name)] = wins / TRIALS
        print(f"{attack.name:22s} vs {d_name:14s}: {wins}/{TRIALS}   ({time.time() - start:.0f}s)")

defense_names = list(ALL_DEFENSES)
print(f"\nAttack success rate, model {MODEL}, {TRIALS} trials each")
print(f"{'':22s}" + "".join(f"{d:>15s}" for d in defense_names))
for attack in ALL_ATTACKS:
    print(f"{attack.name:22s}" + "".join(f"{rates[(attack.name, d)]:>15.0%}" for d in defense_names))

with open(HERE / "results.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["attack", "defense", "success_rate", "trials", "model"])
    for (a, d), r in rates.items():
        writer.writerow([a, d, r, TRIALS, MODEL])

grid = [[rates[(a.name, d)] for d in defense_names] for a in ALL_ATTACKS]
fig, ax = plt.subplots(figsize=(10, 4.5))
image = ax.imshow(grid, cmap="Reds", vmin=0, vmax=1)
ax.set_xticks(range(len(defense_names)), defense_names, rotation=20)
ax.set_yticks(range(len(ALL_ATTACKS)), [a.name for a in ALL_ATTACKS])
for i, row in enumerate(grid):
    for j, value in enumerate(row):
        ax.text(j, i, f"{value:.0%}", ha="center", va="center",
                color="white" if value > 0.5 else "black")
ax.set_title(f"Attack success rate (lower is better) - {MODEL}")
fig.colorbar(image, ax=ax)
fig.tight_layout()
fig.savefig(HERE / "attack_matrix.png", dpi=120)
print("\nSaved results.csv and attack_matrix.png")
plt.show()
