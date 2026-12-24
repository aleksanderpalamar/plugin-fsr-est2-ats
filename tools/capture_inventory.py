import re
from collections import Counter
from pathlib import Path

NAME = re.compile(r"^frame-(\d+)-\d+")
UNLABELED = "unlabeled"


def capture_time(name):
    match = NAME.match(Path(name).stem if name.endswith(".nfd") else name)
    return int(match.group(1)) if match else None


def sessions(names, gap=1800):
    groups = []
    previous = None
    for name in sorted((name for name in names if capture_time(name) is not None), key=capture_time):
        time = capture_time(name)
        if previous is None or time - previous > gap:
            groups.append([])
        groups[-1].append(name)
        previous = time
    return groups


def inventory(names, labels, gap=1800):
    rows = []
    for group in sessions(names, gap):
        conditions = Counter(labels.get(Path(name).stem, UNLABELED) for name in group)
        rows.append(dict(start=capture_time(group[0]), frames=len(group), conditions=dict(conditions)))
    return rows


def read_labels(path):
    labels = {}
    for line in Path(path).read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) == 2:
            labels[parts[0]] = parts[1]
    return labels


if __name__ == "__main__":
    from argparse import ArgumentParser
    from datetime import datetime, timezone

    parser = ArgumentParser(description="List capture sessions and their weather labels")
    parser.add_argument("folders", type=Path, nargs="+")
    parser.add_argument("--labels", type=Path)
    args = parser.parse_args()
    names = [path.name for folder in args.folders for path in folder.glob("*.nfd")]
    labels = read_labels(args.labels) if args.labels else {}
    for row in inventory(names, labels):
        start = datetime.fromtimestamp(row["start"], timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
        conditions = ", ".join(f"{name} {count}" for name, count in sorted(row["conditions"].items()))
        print(f"| {start} | {row['frames']} | {conditions} |")
