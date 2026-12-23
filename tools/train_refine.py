import json
import time
from dataclasses import asdict, replace
from pathlib import Path

import numpy as np
import torch
from PIL import Image

from photo_reference import WEATHER_KINDS, PhotoSplit, curated_photos, frame_kinds
from refine_data import GameFrames, photo_pools
from refine_eval import evaluate, refine
from refine_training import TrainConfig, train

FULL = TrainConfig()
VARIANTS = {"full": FULL, "no-geometry": replace(FULL, geometry=False), "single-scale": replace(FULL, scales=1)}


def photo_sources(pairs):
    sources = []
    for pair in pairs:
        decisions, folder = pair.split(":", 1)
        sources.append((Path(decisions), Path(folder)))
    return sources


def split_photos(sources, split, kind):
    return [path for decisions, folder in sources for path in curated_photos(decisions, folder, split, {kind})]


def kind_pools(sources, split):
    return {kind: photo_pools(split_photos(sources, split, kind)) for kind in sorted(set(WEATHER_KINDS.values()))}


def display(rgb):
    clipped = np.clip(rgb, 0, 1)
    return np.where(clipped <= 0.0031308, clipped * 12.92, 1.055 * clipped ** (1 / 2.4) - 0.055)


def preview_image(before, after):
    return (np.clip(np.concatenate([display(before), display(after)], 1), 0, 1) * 255 + 0.5).astype(np.uint8)


def report_table(results):
    lines = ["| variant | baseline gap | candidate gap | gap closed | structure | tone | change | leak | finite | seconds |",
             "|---|---|---|---|---|---|---|---|---|---|"]
    for name, result in results.items():
        closed = 1 - result["appearance_gap"] / result["baseline_gap"]
        lines.append(f"| {name} | {result['baseline_gap']:.3f} | {result['appearance_gap']:.3f} | {closed:.0%} | "
                     f"{result['structure']:.3f} | {result['tone']:.3f} | {result['change']:.3f} | {result.get('leak', float('nan')):.3f} | "
                     f"{result['finite']} | {result['seconds']:.0f} |")
    return "\n".join(lines) + "\n"


def write_previews(model, frames, config, device, folder, every):
    folder.mkdir(parents=True, exist_ok=True)
    for index in range(0, len(frames), every):
        frame = frames.full(index)
        after = refine(model, frame, config, device)[0].permute(1, 2, 0).cpu().numpy()
        before = frame[0][0].permute(1, 2, 0).numpy()
        Image.fromarray(preview_image(before, after)).save(folder / f"frame-{index:03d}.jpg", quality=90)


def run(args, device):
    sources = photo_sources(args.photos)
    train_pools, validation_pools = kind_pools(sources, PhotoSplit.TRAIN), kind_pools(sources, PhotoSplit.VALIDATION)
    kinds = frame_kinds(args.labels)
    train_frames = GameFrames(sorted(Path(args.train).glob("*.npz")), kinds)
    validation_frames = GameFrames(sorted(Path(args.validation).glob("*.npz")), kinds)
    results = {}
    for name in args.variants:
        config = replace(VARIANTS[name], steps=args.steps, appearance=args.appearance)
        started = time.time()
        model, history = train(config, train_frames, train_pools, device)
        results[name] = {**evaluate(model, validation_frames, validation_pools, device, config),
                         "seconds": time.time() - started, "config": asdict(config), "last": history[-1]}
        torch.save(model.state_dict(), args.output / f"{name}.pt")
        write_previews(model, validation_frames, config, device, args.output / f"preview-{name}", every=4)
        print(name, json.dumps(results[name]), flush=True)
    (args.output / "results.json").write_text(json.dumps(results, indent=1), encoding="utf-8")
    (args.output / "results.md").write_text(report_table(results), encoding="utf-8")


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="Train the one-step refinement network against curated photo statistics")
    parser.add_argument("train")
    parser.add_argument("validation")
    parser.add_argument("--photos", nargs="+", required=True, help="decisions.tsv:folder pairs")
    parser.add_argument("--labels", type=Path, required=True, help="frame weather labels")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--variants", nargs="+", default=list(VARIANTS), choices=list(VARIANTS))
    parser.add_argument("--steps", type=int, default=FULL.steps)
    parser.add_argument("--appearance", type=float, default=FULL.appearance, help="weight of the photo appearance loss")
    arguments = parser.parse_args()
    arguments.output.mkdir(parents=True, exist_ok=True)
    run(arguments, torch.device("cuda" if torch.cuda.is_available() else "cpu"))
