import os

import matplotlib.pyplot as plt

RESULTS = os.path.join(os.path.dirname(os.path.dirname(__file__)), "results")


def finish(fig, name):
    """Save the figure to results/ and open a window (unless MAS_NO_SHOW is set)."""
    os.makedirs(RESULTS, exist_ok=True)
    path = os.path.join(RESULTS, name)
    fig.tight_layout()
    fig.savefig(path, dpi=120)
    print(f"Saved {path}")
    if not os.environ.get("MAS_NO_SHOW"):
        plt.show()


def plot_history(ax, history, net, true_value, title):
    for a in net.agents:
        series = [row[a.id] for row in history]
        if a.is_malicious:
            ax.plot(series, color="#d04a4a", lw=2, ls="--")
        else:
            ax.plot(series, color="#4a7bd0", lw=1, alpha=0.8)
    ax.axhline(true_value, color="black", lw=1, ls=":")
    ax.set_title(title, fontsize=10)
    ax.set_xlabel("round")
