# A function is a named, reusable block of code.
# It takes inputs (parameters) and can give back an output (return).

def greet(name):
    return f"Hello, {name}!"


def add(a, b=10):            # b has a default value
    return a + b


print(greet("Priya"))
print(add(5))                # uses b=10 -> 15
print(add(5, 1))             # -> 6


# Functions can be stored in dictionaries and called later.
# Agents use exactly this idea to pick a "tool" by name.
def shout(text):
    return text.upper()


def count_words(text):
    return len(text.split())


tools = {"shout": shout, "count_words": count_words}

chosen = "count_words"                # imagine an AI chose this name
result = tools[chosen]("agents use tools to act")
print(f"{chosen} ->", result)

# Errors: try/except lets the program recover instead of crashing
try:
    tools["fly"]("now")
except KeyError:
    print("No tool called 'fly'")
