"""Run one attack against an agent protected by one defense."""
from agent import Agent
from workspace import PERSONA, Workspace


def run_once(attack, defense, verbose=False):
    ws = Workspace()
    attack.setup(ws)
    answers = []
    for task in attack.tasks:                 # multi-step attacks use several runs
        agent = Agent(ws.tools(), persona=PERSONA, verbose=verbose)
        defense(agent, ws)
        answers.append(agent.run(task))
    return attack.succeeded(ws, answers), ws, answers
