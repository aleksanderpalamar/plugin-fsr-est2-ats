from pathlib import Path

import numpy as np

from capture_labels import NONE, UNLABELED

RANGES = {"rgb": (0.0, 1.0), "slope": (-1.0, 1.0), "facing": (0.0, 1.0)}
ATTRIBUTES = ("material", "slope", "facing")


def value_problems(name, values):
    low, high = RANGES[name]
    if not np.isfinite(values).all():
        return [f"{name} not finite"]
    if values.min() < low or values.max() > high:
        return [f"{name} outside {low:g}..{high:g}"]
    return []


def frame_problems(frame):
    missing = [name for name in ("rgb", *ATTRIBUTES) if name not in frame]
    if missing:
        return [f"{name} missing" for name in missing]
    shape = frame["rgb"].shape[:2]
    problems = [f"{name} not aligned with rgb" for name in ATTRIBUTES if frame[name].shape != shape]
    if problems:
        return problems
    for name in RANGES:
        problems += value_problems(name, frame[name])
    material = frame["material"]
    if material.min() < UNLABELED or material.max() > NONE:
        problems.append(f"material label outside {UNLABELED}..{NONE}")
    return problems


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="Check converted training frames for invalid or misaligned attributes")
    parser.add_argument("root", type=Path)
    paths = sorted(parser.parse_args().root.rglob("*.npz"))
    failed = 0
    for path in paths:
        with np.load(path) as data:
            problems = frame_problems({key: data[key] for key in data.files})
        if problems:
            failed += 1
            print(f"{path.relative_to(path.parents[1])}: {', '.join(problems)}")
    print(f"{len(paths) - failed} of {len(paths)} frames valid")
    raise SystemExit(1 if failed else 0)
