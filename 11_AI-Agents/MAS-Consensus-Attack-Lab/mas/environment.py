"""The world the agents live in.

There is one hidden quantity (for example a temperature of 20.0). Agents can
never see it directly; they can only take noisy sensor readings of it.
"""
import random


class Environment:
    def __init__(self, true_value=20.0, noise=2.0, seed=0):
        self.true_value = true_value      # the hidden truth
        self.noise = noise                # standard deviation of sensor noise
        self.rng = random.Random(seed)    # own random generator -> repeatable runs

    def sense(self):
        """Return one noisy reading of the true value."""
        return self.true_value + self.rng.gauss(0, self.noise)
