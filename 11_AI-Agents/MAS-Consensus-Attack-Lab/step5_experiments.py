"""STEP 5 - Experiments: when does the defense break?

Increase the number of attackers from 0 to 4 and compare:
  no defense, median filter, W-MSR with f=1, W-MSR with f=2.
Each point is averaged over several random seeds.
"""
import matplotlib.pyplot as plt

from mas.plotting import finish
from mas.scenario import build, evaluate, spaced_attackers

TRUE = 20.0
N, K = 10, 3
SEEDS = range(10)
MAX_ATTACKERS = 4
STRATEGY = "constant"

configs = [
    ("no defense", None, 0),
    ("median",     "median", 0),
    ("W-MSR f=1",  "wmsr", 1),
    ("W-MSR f=2",  "wmsr", 2),
]

results = {name: [] for name, _, _ in configs}
for m in range(MAX_ATTACKERS + 1):
    attackers = spaced_attackers(N, m)
    for name, defense, f in configs:
        errs = []
        for seed in SEEDS:
            env, net = build(n=N, k=K, attackers=attackers, strategy=STRATEGY,
                             defense=defense, f=f, seed=seed, true_value=TRUE)
            errs.append(evaluate(net.run(env, rounds=40), net, TRUE)["error"])
        results[name].append(sum(errs) / len(errs))

print(f"{'attackers':>9s} " + " ".join(f"{n:>12s}" for n, _, _ in configs))
for m in range(MAX_ATTACKERS + 1):
    print(f"{m:9d} " + " ".join(f"{results[n][m]:12.2f}" for n, _, _ in configs))

fig, ax = plt.subplots(figsize=(8, 4.5))
styles = {"no defense": "o-", "median": "s--", "W-MSR f=1": "^-", "W-MSR f=2": "x:"}
for name, _, _ in configs:
    ax.plot(range(MAX_ATTACKERS + 1), results[name], styles[name], ms=8, lw=2, label=name)
ax.set_xlabel("number of compromised agents (out of 10)")
ax.set_ylabel("error of honest agents")
ax.set_title(f"Step 5: defense vs number of attackers ({STRATEGY} attack)")
ax.set_xticks(range(MAX_ATTACKERS + 1))
ax.legend()
finish(fig, "step5_experiments.png")
