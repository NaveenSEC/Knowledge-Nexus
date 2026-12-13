"""Defenses: filters an honest agent applies to incoming messages.

Every defense has the same shape:  filter(own_value, values) -> kept values
"""
import statistics


def make_wmsr(f):
    """W-MSR (Weighted Mean-Subsequence-Reduced).

    Throw away up to f received values that are LARGER than my own and up to
    f that are SMALLER, then average the rest. Survives up to f attackers in
    each agent's neighbourhood, provided the network is well connected.
    """
    def wmsr(own, values):
        values = sorted(values)
        above = [v for v in values if v > own]
        below = [v for v in values if v < own]
        equal = [v for v in values if v == own]
        above = above[:-f] if len(above) > f else []    # drop f largest
        below = below[f:] if len(below) > f else []     # drop f smallest
        return below + equal + above
    return wmsr


def median_filter(own, values):
    """Simpler baseline: replace all messages by their median."""
    return [statistics.median(values)] if values else []
