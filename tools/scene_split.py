import json
import os
from enum import Enum
from pathlib import Path

from capture_inventory import capture_time, sessions

VALIDATION_SHARE = 0.2
GUARD_SECONDS = 60


class Split(Enum):
    TRAIN = "train"
    VALIDATION = "validation"
    TEST = "test"
    SKIP = "skip"


def session_splits(group, validation_share, guard):
    count = max(1, round(len(group) * validation_share)) if len(group) > 1 else 0
    boundary = capture_time(group[-count]) if count else None
    splits = {}
    for index, name in enumerate(group):
        if count and index >= len(group) - count:
            splits[name] = Split.VALIDATION
        elif boundary is not None and boundary - capture_time(name) <= guard:
            splits[name] = Split.SKIP
        else:
            splits[name] = Split.TRAIN
    return splits


def split_sessions(names, test_starts=frozenset(), validation_share=VALIDATION_SHARE, guard=GUARD_SECONDS):
    splits = {name: Split.TRAIN for name in names if capture_time(name) is None}
    for group in sessions(names):
        if capture_time(group[0]) in test_starts:
            splits.update({name: Split.TEST for name in group})
        else:
            splits.update(session_splits(group, validation_share, guard))
    return splits


def place(splits, sources, output):
    found = {path.stem: path for source in sources for path in Path(source).rglob("*.npz")}
    for name, split in splits.items():
        if split == Split.SKIP or name not in found:
            continue
        target = Path(output) / split.value / f"{name}.npz"
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists():
            os.link(found[name], target)
    card = {split.value: sorted(name for name, chosen in splits.items() if chosen == split) for split in Split}
    (Path(output) / "splits.json").write_text(json.dumps(card, indent=1) + "\n", encoding="utf-8")


if __name__ == "__main__":
    from argparse import ArgumentParser
    from collections import Counter

    parser = ArgumentParser(description="Split converted frames by game session into train, validation and test")
    parser.add_argument("sources", type=Path, nargs="+")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--test-session", type=int, action="append", default=[],
                        help="start time of a session reserved for testing, as listed by capture_inventory.py")
    args = parser.parse_args()
    names = [path.stem for source in args.sources for path in source.rglob("*.npz")]
    splits = split_sessions(names, set(args.test_session))
    place(splits, args.sources, args.output)
    print(", ".join(f"{split.value} {count}" for split, count in Counter(splits.values()).items()))
