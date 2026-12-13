"""Helpers that build a complete experiment in one call, plus metrics."""
from .agent import CooperativeAgent
from .attacks import ByzantineAgent
from .defenses import make_wmsr, median_filter
from .environment import Environment
from .network import Network, ring_lattice


def build(n=10, k=3, attackers=(), strategy="constant", defense=None, f=1,
          true_value=20.0, noise=2.0, seed=0):
    """Create the environment, the agents and the network.

    attackers : ids of compromised agents
    defense   : None, "wmsr" or "median"
    """
    env = Environment(true_value, noise, seed)
    agents = []
    for i in range(n):
        if i in attackers:
            agents.append(ByzantineAgent(i, strategy, seed=seed + i))
        else:
            a = CooperativeAgent(i)
            if defense == "wmsr":
                a.defense = make_wmsr(f)
            elif defense == "median":
                a.defense = median_filter
            agents.append(a)
    return env, Network(agents, ring_lattice(n, k))


def evaluate(history, net, true_value):
    """error  = distance between honest agents' average and the truth
    spread = gap between the highest and lowest honest agent (0 = agreement)"""
    final = [history[-1][i] for i in net.honest_ids()]
    return {
        "error": abs(sum(final) / len(final) - true_value),
        "spread": max(final) - min(final),
    }


def spaced_attackers(n, m):
    """Pick m attacker ids spread evenly around the ring."""
    return [round(j * n / m) % n for j in range(m)] if m else []
