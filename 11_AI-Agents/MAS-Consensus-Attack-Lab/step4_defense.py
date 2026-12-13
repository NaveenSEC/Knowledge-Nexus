"""STEP 4 - Defense: honest agents filter what they hear.

Same three attacks as Step 3, now with each honest agent using W-MSR (f=1):
drop the most extreme value above and below its own before averaging.
"""
import matplotlib.pyplot as plt

from mas.plotting import finish, plot_history
from mas.scenario import build, evaluate

TRUE = 20.0
strategies = ["constant", "drift", "random"]

fig, axes = plt.subplots(2, 3, figsize=(15, 8), sharey=True)
print(f"{'strategy':10s} {'no defense':>12s} {'W-MSR':>8s}")
for col, s in enumerate(strategies):
    errors = []
    for row, defense in enumerate([None, "wmsr"]):
        env, net = build(attackers=[0], strategy=s, defense=defense, f=1,
                         seed=0, true_value=TRUE)
        history = net.run(env, rounds=40)
        m = evaluate(history, net, TRUE)
        errors.append(m["error"])
        label = "W-MSR" if defense else "no defense"
        plot_history(axes[row][col], history, net, TRUE,
                     f"{s} attack, {label}\nerror={m['error']:.2f}")
        axes[row][col].set_ylim(0, 100)
    print(f"{s:10s} {errors[0]:12.2f} {errors[1]:8.2f}")
axes[0][0].set_ylabel("agent estimate")
axes[1][0].set_ylabel("agent estimate")
finish(fig, "step4_defense.png")
