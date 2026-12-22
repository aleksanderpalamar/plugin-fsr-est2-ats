import struct
from dataclasses import dataclass
from pathlib import Path

import numpy as np

HEADER = struct.Struct("<4I3fI")
BGRA = {87, 90, 91}
RGBA = {27, 28, 29}
FLOAT_DEPTH = {39, 40, 41}
PACKED_DEPTH = {44, 45, 46}
WIDE_DEPTH = {19, 20, 21}


@dataclass
class Projection:
    near: float
    far: float
    vertical_fov: float
    reversed: bool
    floor: float = 0.0


@dataclass
class Capture:
    display: np.ndarray
    view_depth: np.ndarray
    vertical_fov: float


def decode_color(data, width, height, color_format):
    texels = np.frombuffer(data, np.uint8).reshape(height, width, 4)[..., :3]
    if color_format in BGRA:
        texels = texels[..., ::-1]
    elif color_format not in RGBA:
        raise ValueError(f"Unsupported color format {color_format}")
    return texels.astype(np.float32) / 255.0


def decode_depth(data, width, height, depth_format):
    if depth_format in FLOAT_DEPTH:
        return np.frombuffer(data, "<f4").reshape(height, width)
    if depth_format in PACKED_DEPTH:
        words = np.frombuffer(data, "<u4").reshape(height, width)
        return (words & 0xFFFFFF).astype(np.float32) / 0xFFFFFF
    if depth_format in WIDE_DEPTH:
        return np.frombuffer(data, "<f4").reshape(height, width, 2)[..., 0]
    raise ValueError(f"Unsupported depth format {depth_format}")


def linear_depth(device, projection):
    near, far = projection.near, projection.far
    standard = 1.0 - (device - projection.floor) if projection.reversed else device + projection.floor
    background = standard >= 0.999999
    view = far * near / np.maximum(far - standard * (far - near), 1e-9)
    return np.where(background, np.inf, view).astype(np.float32)


def read_capture(path: Path, projection: Projection | None = None) -> Capture:
    data = Path(path).read_bytes()
    if len(data) < 8 + HEADER.size or data[:4] != b"NFXD" or struct.unpack_from("<I", data, 4)[0] != 1:
        raise ValueError(f"{path} is not a NeuralFX capture")
    width, height, color_format, depth_format, near, far, fov, reversed_depth = HEADER.unpack_from(data, 8)
    start = 8 + HEADER.size
    color_end = start + width * height * 4
    depth_bytes = len(data) - color_end
    if width * height == 0 or depth_bytes not in (width * height * 4, width * height * 8):
        raise ValueError(f"{path} has an inconsistent size")
    display = decode_color(data[start:color_end], width, height, color_format)
    device = decode_depth(data[color_end:], width, height, depth_format)
    projection = projection or Projection(near, far, fov, bool(reversed_depth))
    return Capture(display, linear_depth(device, projection), projection.vertical_fov)
