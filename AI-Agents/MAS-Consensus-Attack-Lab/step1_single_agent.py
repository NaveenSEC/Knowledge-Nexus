"""STEP 1 - One agent on its own.

The agent repeatedly runs perceive -> decide -> act. Each sensor reading is
noisy, but by remembering all readings and averaging them, its estimate gets
closer to the truth over time.
"""
import matplotlib.pyplot as plt

from mas.agent import Agent
from mas.environment import Environment
from mas.plotting import finish

env = Environment(true_value=20.0, noise=2.0, seed=1)
agent = Agent("solo")

readings, estimates = [], []
for t in range(50):
    estimate = agent.step(env)
    readings.append(agent.readings[-1])
    estimates.append(estimate)
    if t < 5 or t % 10 == 9:
        print(f"t={t:2d}  reading={readings[-1]:6.2f}  estimate={estimate:6.2f}")

print(f"\nFinal error: {abs(estimates[-1] - env.true_value):.3f}")

fig, ax = plt.subplots(figsize=(8, 4))
ax.plot(readings, "o", color="#bbbbbb", ms=4, label="raw sensor reading")
ax.plot(estimates, color="#4a7bd0", lw=2, label="agent's estimate")
ax.axhline(env.true_value, color="black", ls=":", label="true value")
ax.set_xlabel("time step")
ax.set_ylabel("value")
ax.set_title("Step 1: a single agent learning from noisy readings")
ax.legend()
finish(fig, "step1_single_agent.png")
