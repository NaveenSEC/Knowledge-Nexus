"""Agents.

Agent            - a single agent with the classic perceive -> decide -> act loop.
CooperativeAgent - an agent that can also send and receive messages, so many of
                   them can work together as a multi-agent system.
"""


class Agent:
    """A single, standalone agent.

    perceive : read a sensor and store the reading in memory
    decide   : turn everything in memory into a belief (here: the mean)
    act      : report that belief to the outside world
    """

    def __init__(self, agent_id):
        self.id = agent_id
        self.readings = []        # memory
        self.estimate = None      # current belief about the true value

    def perceive(self, env):
        reading = env.sense()
        self.readings.append(reading)
        return reading

    def decide(self):
        self.estimate = sum(self.readings) / len(self.readings)
        return self.estimate

    def act(self):
        return self.estimate

    def step(self, env):
        """One full cycle of the agent loop."""
        self.perceive(env)
        self.decide()
        return self.act()


class CooperativeAgent(Agent):
    """An agent that talks to neighbours.

    Each agent takes ONE sensor reading at the start, so on its own it is
    stuck with a noisy guess. By repeatedly averaging its estimate with what
    its neighbours send, the whole group converges on the average of all
    readings, which is much closer to the truth (consensus).
    """

    is_malicious = False

    def __init__(self, agent_id):
        super().__init__(agent_id)
        self.neighbours = []      # ids of agents it can talk to (set by Network)
        self.defense = None       # optional filter function, added in Step 4

    def initialise(self, env):
        self.perceive(env)
        self.decide()

    def send(self, t):
        """Message broadcast to neighbours in round t."""
        return self.estimate

    def receive(self, inbox):
        """Update the estimate from the neighbours' messages."""
        values = list(inbox)
        if self.defense is not None:
            values = self.defense(self.estimate, values)
        self.estimate = (self.estimate + sum(values)) / (1 + len(values))
