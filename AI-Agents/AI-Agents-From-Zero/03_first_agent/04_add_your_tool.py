"""Exercise: give the agent a new skill by writing one function.

Here we add a unit converter. Try adding your own (e.g. a dictionary lookup).
"""
from agent import Agent
from tools import TOOLS


def km_to_miles(text):
    try:
        return f"{float(text.split()[0]) * 0.621371:.2f} miles"
    except (ValueError, IndexError):
        return "Error: give a number of kilometres, e.g. '42'"


my_tools = dict(TOOLS)
my_tools["km_to_miles"] = (km_to_miles, "Convert kilometres to miles. Input: a number")

agent = Agent(my_tools)
print("FINAL:", agent.run("A marathon is 42.195 km. How many miles is that?"))
