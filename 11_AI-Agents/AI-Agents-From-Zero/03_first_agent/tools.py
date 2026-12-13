"""Tools: ordinary Python functions the agent is allowed to call.

Each tool takes one text input and returns text. The description tells the
LLM what the tool does - the LLM only ever sees the name and description.
"""
import ast
import operator
from datetime import datetime
from pathlib import Path

NOTES_FILE = Path(__file__).parent / "notes.txt"


def calculator(expression):
    """Safely evaluate arithmetic like '12 * (3 + 4)'. (Never use eval() on AI output!)"""
    ops = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul,
           ast.Div: operator.truediv, ast.Pow: operator.pow, ast.USub: operator.neg,
           ast.Mod: operator.mod}

    def walk(node):
        if isinstance(node, ast.Constant) and isinstance(node.value, (int, float)):
            return node.value
        if isinstance(node, ast.BinOp) and type(node.op) in ops:
            return ops[type(node.op)](walk(node.left), walk(node.right))
        if isinstance(node, ast.UnaryOp) and type(node.op) in ops:
            return ops[type(node.op)](walk(node.operand))
        raise ValueError("only numbers and + - * / % ** are allowed")

    try:
        return str(walk(ast.parse(expression.replace(",", ""), mode="eval").body))
    except Exception as error:
        return f"Error: {error}"


def get_time(_=""):
    return datetime.now().strftime("%A %d %B %Y, %H:%M")


def search_notes(query):
    """Return lines from notes.txt that share words with the query."""
    words = {w.lower().strip("?.,") for w in query.split() if len(w) > 2}
    hits = [line for line in NOTES_FILE.read_text().splitlines()
            if words & {w.lower().strip("?.,:") for w in line.split()}]
    return "\n".join(hits) if hits else "No matching notes."


TOOLS = {
    "calculator": (calculator, "Evaluate an arithmetic expression. Input example: 1234 * 5678"),
    "get_time": (get_time, "Get the current date and time. Input: empty string"),
    "search_notes": (search_notes, "Search the user's personal notes. Input: a few keywords"),
}
