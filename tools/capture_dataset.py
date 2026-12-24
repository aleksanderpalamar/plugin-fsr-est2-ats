from pathlib import Path

import numpy as np

from capture_format import Projection, read_capture
from capture_labels import material_labels, surface_facing, surface_slope
from scene_split import Split, split_sessions

PREVIEW = np.array([[0.55, 0.55, 0.55], [0.1, 0.8, 0.1], [0.9, 0.1, 0.1], [0.2, 0.4, 0.9], [0.6, 0.9, 1.0]])


def linear(display):
    return np.where(display <= 0.04045, display / 12.92, ((display + 0.055) / 1.055) ** 2.4).astype(np.float32)


def preview(display, labels):
    image = display * 0.35
    known = labels >= 0
    image[known] = image[known] + PREVIEW[labels[known]] * 0.65
    return (np.clip(image, 0, 1) * 255).astype(np.uint8)


def write_ppm(path, image):
    height, width, _ = image.shape
    path.write_bytes(f"P6 {width} {height} 255\n".encode() + image.tobytes())


def convert(source: Path, output: Path, projection: Projection | None = None, test_starts=frozenset()):
    captures = sorted(Path(source).glob("*.nfd"))
    if not captures:
        raise ValueError(f"No captures in {source}")
    splits = split_sessions([path.stem for path in captures], test_starts)
    for folder in (*(split.value for split in Split if split != Split.SKIP), "preview"):
        (output / folder).mkdir(parents=True, exist_ok=True)
    for path in captures:
        split = splits[path.stem]
        if split == Split.SKIP:
            print(f"{path.name}: skipped next to validation")
            continue
        capture = read_capture(path, projection)
        slope = surface_slope(capture.view_depth, capture.vertical_fov)
        labels = material_labels(capture.display, capture.view_depth, slope)
        rgb = linear(capture.display)
        facing = surface_facing(capture.view_depth, capture.vertical_fov)
        np.savez_compressed(output / split.value / f"{path.stem}.npz", rgb=rgb, material=labels, slope=slope,
                            facing=facing, targets=np.zeros_like(rgb))
        write_ppm(output / "preview" / f"{path.stem}.ppm", preview(capture.display, labels))
        print(f"{path.name}: {split.value}, labeled {np.mean(labels >= 0):.0%}")


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="Convert NeuralFX dataset captures into training frames")
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--projection", nargs=5, metavar=("NEAR", "FAR", "FOV", "DEPTH", "FLOOR"),
                        help="override the recorded projection, for example 0.19 5000 45 reversed 0.01")
    parser.add_argument("--test-session", type=int, action="append", default=[],
                        help="start time of a session reserved for testing, as listed by capture_inventory.py")
    arguments = parser.parse_args()
    override = None
    if arguments.projection:
        near, far, fov, depth, floor = arguments.projection
        override = Projection(float(near), float(far), float(fov), depth == "reversed", float(floor))
    convert(arguments.source, arguments.output, override, set(arguments.test_session))
