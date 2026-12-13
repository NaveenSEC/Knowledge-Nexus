"""STEP 2 - Many agents cooperating.

10 agents each take ONE noisy reading. Alone, each is stuck with its error.
By exchanging estimates with their neighbours and averaging, they all agree
on one value that is better than most individual readings.
"""
import matplotlib.pyplot as plt

from mas.agent import CooperativeAgent
from mas.environment import Environment
from mas.network import Network, ring_lattice
from mas.plotting import finish, plot_history

TRUE = 20.0
N, K = 10, 3                                     # 10 agents, 3 neighbours each side

env = Environment(true_value=TRUE, noise=2.0, seed=0)
agents = [CooperativeAgent(i) for i in range(N)]
net = Network(agents, ring_lattice(N, K))
history = net.run(env, rounds=30)

start, end = history[0], history[-1]
print("Initial readings :", " ".join(f"{v:5.1f}" for v in start))
print("After 30 rounds  :", " ".join(f"{v:5.1f}" for v in end))
avg_alone = sum(abs(v - TRUE) for v in start) / N
error = abs(sum(end) / N - TRUE)
print(f"\nAverage error of an agent alone : {avg_alone:.3f}")
print(f"Error after cooperating         : {error:.3f}")
print(f"Disagreement (spread)           : {max(end) - min(end):.5f}")

fig, ax = plt.subplots(figsize=(8, 4))
plot_history(ax, history, net, TRUE, "Step 2: 10 agents reaching consensus")
ax.set_ylabel("agent estimate")
finish(fig, "step2_multi_agent.png")
