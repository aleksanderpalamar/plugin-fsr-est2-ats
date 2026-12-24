import math
from enum import Enum

Z_95 = 1.959964
MINIMUM_VOTES = 20


class Verdict(Enum):
    CANDIDATE = "candidate"
    BASELINE = "baseline"
    UNDECIDED = "undecided"


def wilson_interval(wins, votes, z=Z_95):
    if votes <= 0:
        return None
    share = wins / votes
    spread = z * z / votes
    center = (share + spread / 2) / (1 + spread)
    margin = z * math.sqrt(share * (1 - share) / votes + spread / (4 * votes)) / (1 + spread)
    return center - margin, center + margin


def verdict(wins, votes, minimum=MINIMUM_VOTES):
    interval = wilson_interval(wins, votes)
    if interval is None or votes < minimum:
        return Verdict.UNDECIDED
    low, high = interval
    if low > 0.5:
        return Verdict.CANDIDATE
    if high < 0.5:
        return Verdict.BASELINE
    return Verdict.UNDECIDED


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="Decide a blind A/B comparison from candidate wins and total votes")
    parser.add_argument("wins", type=int)
    parser.add_argument("votes", type=int)
    args = parser.parse_args()
    low, high = wilson_interval(args.wins, args.votes) or (float("nan"), float("nan"))
    print(f"preference {args.wins}/{args.votes}, 95% interval {low:.3f}-{high:.3f}: {verdict(args.wins, args.votes).value}")
