"""STEP 3 - Attack: one agent is compromised.

Agent 0 becomes Byzantine. We try three attack strategies and see how far
the honest agents are pulled away from the truth.
"""
import matplotlib.pyplot as plt

from mas.agent import CooperativeAgent
from mas.attacks import ByzantineAgent
from mas.environment import Environment
from mas.network import Network, ring_lattice
from mas.plotting import finish, plot_history

TRUE = 20.0
N, K = 10, 3
ATTACKER = 0
strategies = ["constant", "drift", "random"]

fig, axes = plt.subplots(1, 3, figsize=(15, 4), sharey=True)
print(f"{'strategy':10s} {'error':>8s} {'spread':>8s}")
for ax, s in zip(axes, strategies):
    env = Environment(true_value=TRUE, noise=2.0, seed=0)
    agents = [ByzantineAgent(i, strategy=s) if i == ATTACKER else CooperativeAgent(i)
              for i in range(N)]
    net = Network(agents, ring_lattice(N, K))
    history = net.run(env, rounds=40)

    honest = [history[-1][i] for i in net.honest_ids()]
    error = abs(sum(honest) / len(honest) - TRUE)
    spread = max(honest) - min(honest)
    print(f"{s:10s} {error:8.2f} {spread:8.2f}")
    plot_history(ax, history, net, TRUE, f"{s} attack, no defense\nerror={error:.2f}")
    ax.set_ylim(0, 100)
axes[0].set_ylabel("agent estimate (red = attacker)")
finish(fig, "step3_attack.png")
