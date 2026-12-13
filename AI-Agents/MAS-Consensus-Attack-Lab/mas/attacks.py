"""Attacks: compromised (Byzantine) agents that break the protocol.

A Byzantine agent sits inside the network and looks like any other agent, but
it sends whatever it likes and ignores what it receives.

Strategies
  constant : always send the same wrong value (loud, easy to spot)
  drift    : start at its honest reading and creep upward every round (stealthy)
  random   : send random garbage each round (noisy disruption)
"""
import random

from .agent import CooperativeAgent


class ByzantineAgent(CooperativeAgent):
    is_malicious = True

    def __init__(self, agent_id, strategy="constant", target=60.0, rate=1.5, seed=0):
        super().__init__(agent_id)
        self.strategy = strategy
        self.target = target
        self.rate = rate
        self.rng = random.Random(seed)
        self.start = None

    def initialise(self, env):
        super().initialise(env)
        self.start = self.estimate          # its honest-looking starting point

    def send(self, t):
        if self.strategy == "constant":
            lie = self.target
        elif self.strategy == "drift":
            lie = self.start + self.rate * t
        elif self.strategy == "random":
            lie = self.rng.uniform(0, 100)
        else:
            raise ValueError(f"unknown strategy {self.strategy!r}")
        self.estimate = lie                 # so the plots show what it claims
        return lie

    def receive(self, inbox):
        pass                                # ignores everyone
