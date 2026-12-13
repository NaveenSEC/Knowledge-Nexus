"""Run the four-agent team on a clean knowledge base and save the brief."""
from pathlib import Path

from team import MessageBus, make_researcher, run_team

bus = MessageBus()
brief = run_team(bus, make_researcher(verbose=True))

print("\n================ FINAL BRIEF ================\n" + brief)
print(f"\nMessages exchanged between agents: {len(bus.log)}")
(Path(__file__).parent / "brief.md").write_text(brief)
