import re
from dataclasses import dataclass, field
from pathlib import Path
from statistics import median

from perf_report import PERF, fields, number

HOOK = "Swapchain Present and ResizeBuffers hooked"
GPU = re.compile(r"GPU plugin average: ([0-9.]+) ms")
LOADING_MS = 1000.0
REPORTED = ("fps", "p50_ms", "p95_ms", "p99_ms", "low1_fps")


@dataclass
class GameSession:
    windows: list = field(default_factory=list)
    gpu_ms: list = field(default_factory=list)


def read_line(session, line):
    window = PERF.search(line)
    if window:
        values = fields(window.group(1))
        session.windows.append({key: number(values, key) for key in values})
        return
    gpu = GPU.search(line)
    if gpu:
        session.gpu_ms.append(float(gpu.group(1)))


def game_sessions(text):
    found = []
    for line in text.splitlines():
        if HOOK in line or not found:
            found.append(GameSession())
            if HOOK in line:
                continue
        read_line(found[-1], line)
    return found


def summary(session):
    playing = [window for window in session.windows if window.get("max_ms", 0.0) < LOADING_MS]
    if not playing:
        return None
    result = {key: median(window[key] for window in playing) for key in REPORTED}
    result["windows"] = len(playing)
    result["gpu_ms"] = median(session.gpu_ms) if session.gpu_ms else None
    return result


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="Summarize the NeuralFX performance log per game session")
    parser.add_argument("log", type=Path)
    text = parser.parse_args().log.read_text(encoding="utf-8", errors="replace")
    for index, session in enumerate(game_sessions(text), 1):
        result = summary(session)
        if result is None:
            continue
        gpu = "n/a" if result["gpu_ms"] is None else f"{result['gpu_ms']:.2f}"
        print(f"| {index} | {result['windows']} | {result['fps']:.1f} | {result['p50_ms']:.2f} | "
              f"{result['p95_ms']:.2f} | {result['p99_ms']:.2f} | {result['low1_fps']:.1f} | {gpu} |")
