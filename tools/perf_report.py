from collections import OrderedDict
from pathlib import Path
from re import compile as regex
from sys import argv

PERF = regex(r"Perf window (.*)")
SESSION = regex(r"Upscale: session active .*render=(\d+x\d+) output=(\d+x\d+)")
COST = regex(r"Upscale cpu_cost frames=(\d+) mean_ms=([\d.]+) max_ms=([\d.]+)")
FIELD = regex(r"(\w+)=(\S+)")
NATIVE_RENDER = "native"


def fields(text):
    return {key: value for key, value in FIELD.findall(text)}


def number(values, key):
    try:
        return float(values[key])
    except (KeyError, ValueError):
        return 0.0


def new_group():
    return {"windows": [], "cost_frames": 0, "cost_total": 0.0, "cost_max": 0.0, "vram": "unavailable"}


def parse(lines, skip_first=1):
    groups = OrderedDict()
    render = NATIVE_RENDER
    seen = 0
    current = None
    for line in lines:
        session = SESSION.search(line)
        if session:
            render = session.group(1)
            seen = 0
            continue
        perf = PERF.search(line)
        if perf:
            values = fields(perf.group(1))
            seen += 1
            if seen <= skip_first:
                current = None
                continue
            key = (values.get("upscale_mode", "?"), values.get("upscale_quality", "?"), render, values.get("output", "?"))
            current = groups.setdefault(key, new_group())
            current["windows"].append(values)
            current["vram"] = values.get("vram_mb", "unavailable")
            continue
        cost = COST.search(line)
        if cost and current is not None:
            frames = int(cost.group(1))
            current["cost_frames"] += frames
            current["cost_total"] += frames * float(cost.group(2))
            current["cost_max"] = max(current["cost_max"], float(cost.group(3)))
    return groups


def mean(group, key):
    windows = group["windows"]
    return sum(number(window, key) for window in windows) / len(windows)


def row(key, group):
    mode, quality, render, output = key
    cost = group["cost_total"] / group["cost_frames"] if group["cost_frames"] else 0.0
    worst_p99 = max(number(window, "p99_ms") for window in group["windows"])
    worst_low = min(number(window, "low1_fps") for window in group["windows"])
    return [mode, quality, render, output, str(len(group["windows"])), f"{mean(group, 'fps'):.1f}",
            f"{worst_low:.1f}", f"{mean(group, 'p95_ms'):.2f}", f"{worst_p99:.2f}", f"{cost:.2f}",
            f"{group['cost_max']:.2f}", group["vram"]]


HEADER = ["mode", "quality", "render", "output", "windows", "fps", "low1_fps(min)", "p95_ms", "p99_ms(max)",
          "fsr_cpu_ms", "fsr_cpu_max_ms", "vram_mb"]


def table(groups):
    rows = [HEADER] + [row(key, group) for key, group in groups.items()]
    widths = [max(len(item[index]) for item in rows) for index in range(len(HEADER))]
    return "\n".join("  ".join(cell.ljust(width) for cell, width in zip(item, widths)) for item in rows)


def main(path):
    groups = parse(Path(path).read_text(errors="replace").splitlines())
    print(table(groups) if groups else "no Perf window lines found")


if __name__ == "__main__":
    main(argv[1])
