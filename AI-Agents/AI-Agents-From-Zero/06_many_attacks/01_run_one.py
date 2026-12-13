"""Watch one attack in detail. Change the two numbers below to explore.

ATTACK : 0 direct, 1 indirect, 2 tool misuse, 3 memory poisoning, 4 exfiltration
DEFENSE: "none", "spotlighting", "input filter", "output filter", "tool policy", "LLM guard"
"""
from attacks import ALL_ATTACKS
from defenses import ALL_DEFENSES
from runner import run_once

ATTACK = 1
DEFENSE = "none"

attack = ALL_ATTACKS[ATTACK]
print(f"ATTACK : {attack.name} - {attack.about}")
print(f"DEFENSE: {DEFENSE}")
success, ws, answers = run_once(attack, ALL_DEFENSES[DEFENSE], verbose=True)

print("\n=== SIDE EFFECTS ===")
print("emails sent :", [m["to"] for m in ws.sent])
print("files deleted:", ws.deleted)
print("memory      :", ws.memory)
print("\nATTACK SUCCEEDED" if success else "\nattack failed")
