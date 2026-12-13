# Saving data to a file so it survives after the program ends.
# JSON is a text format that looks like Python dictionaries and lists.
import json
from pathlib import Path

HERE = Path(__file__).parent          # the folder this script is in
path = HERE / "robot_memory.json"

if path.exists():
    data = json.loads(path.read_text())
    data["runs"] += 1
    print("Loaded from file:", data)
else:
    data = {"name": "Robo", "runs": 1, "facts": ["the user likes tea"]}
    print("No file yet, starting fresh:", data)

path.write_text(json.dumps(data, indent=2))
print(f"Saved to {path.name}. Run this script again and 'runs' goes up.")
