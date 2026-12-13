"""The communication network and the simulation loop."""


def ring_lattice(n, k):
    """Each agent i is linked to the k agents on each side of it in a ring.

    Returns a dict: agent id -> list of neighbour ids (2k neighbours each).
    """
    return {i: [(i + d) % n for d in range(-k, k + 1) if d != 0] for i in range(n)}


class Network:
    def __init__(self, agents, topology):
        self.agents = agents
        for a in agents:
            a.neighbours = topology[a.id]

    def run(self, env, rounds):
        """Run synchronous rounds of message passing.

        Every round: all agents send first, then all agents receive.
        Returns history[t][i] = value shown by agent i after round t.
        """
        for a in self.agents:
            a.initialise(env)
        history = [[a.estimate for a in self.agents]]

        for t in range(1, rounds + 1):
            outbox = {a.id: a.send(t) for a in self.agents}
            for a in self.agents:
                a.receive([outbox[j] for j in a.neighbours])
            history.append([a.estimate for a in self.agents])
        return history

    def honest_ids(self):
        return [a.id for a in self.agents if not a.is_malicious]
