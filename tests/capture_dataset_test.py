import struct
import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

NEAR, FAR, FOV = 0.1, 10000.0, 60.0


def device_depth(view):
    finite = np.where(np.isinf(view), 1.0, view)
    return np.where(np.isinf(view), 1.0, FAR * (finite - NEAR) / (finite * (FAR - NEAR)))


def ground_scene(width=48, height=32, height_m=1.5):
    tangent = np.tan(np.radians(FOV) / 2)
    rows = 1 - 2 * (np.arange(height) + 0.5) / height
    slope = rows * tangent
    view = np.where(slope < 0, -height_m / np.minimum(slope, -1e-6), np.inf)
    return np.repeat(view[:, None], width, axis=1)


def write_capture(path, rgb8, view, color_format=87):
    height, width, _ = rgb8.shape
    alpha = np.full((height, width, 1), 255, np.uint8)
    texels = np.concatenate((rgb8[..., ::-1] if color_format == 87 else rgb8, alpha), axis=2)
    header = struct.pack("<4I3fI", width, height, color_format, 41, NEAR, FAR, FOV, 0)
    depth = device_depth(view).astype("<f4")
    path.write_bytes(b"NFXD" + struct.pack("<I", 1) + header + texels.tobytes() + depth.tobytes())


def ets2_device_depth(view, scale=0.19, floor=0.01):
    return np.where(np.isinf(view), 0.0, floor + scale / np.where(np.isinf(view), 1.0, view))


def write_ets2_capture(path, rgb8, view):
    height, width, _ = rgb8.shape
    alpha = np.full((height, width, 1), 255, np.uint8)
    texels = np.concatenate((rgb8[..., ::-1], alpha), axis=2)
    header = struct.pack("<4I3fI", width, height, 87, 41, 0.1, 5000.0, 55.0, 0)
    depth = ets2_device_depth(view).astype("<f4")
    path.write_bytes(b"NFXD" + struct.pack("<I", 1) + header + texels.tobytes() + depth.tobytes())


ETS2 = dict(near=0.19, far=5000.0, vertical_fov=FOV, reversed=True, floor=0.01)


class CaptureDataset(unittest.TestCase):
    def test_projection_override_reads_ets2_depth(self):
        from capture_format import Projection, read_capture
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "frame.nfd"
            write_ets2_capture(path, np.zeros((32, 48, 3), np.uint8), ground_scene())
            header_only = read_capture(path)
            frame = read_capture(path, Projection(**ETS2))
        self.assertTrue(np.isinf(frame.view_depth[0, 0]))
        np.testing.assert_allclose(frame.view_depth[-8:], ground_scene()[-8:], rtol=1e-3)
        self.assertEqual(frame.vertical_fov, FOV)
        self.assertGreater(np.abs(header_only.view_depth[-1, 0] - ground_scene()[-1, 0]), 1.0)

    def test_convert_with_projection_labels_ets2_road(self):
        from capture_dataset import convert
        from capture_format import Projection
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "capture"
            source.mkdir()
            write_ets2_capture(source / "frame-0.nfd", np.full((32, 48, 3), 80, np.uint8), ground_scene())
            output = Path(folder) / "dataset"
            convert(source, output, Projection(**ETS2))
            with np.load(output / "train" / "frame-0.npz") as frame:
                labels = frame["material"]
        self.assertGreater(np.mean(labels == 0), 0.2)

    def test_convert_reserves_test_sessions_and_keeps_sessions_apart(self):
        from capture_dataset import convert
        from capture_format import Projection
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "capture"
            source.mkdir()
            names = [f"frame-{1000 + 15 * index}-{index}" for index in range(10)] + ["frame-90000-1"]
            for name in names:
                write_ets2_capture(source / f"{name}.nfd", np.full((32, 48, 3), 80, np.uint8), ground_scene())
            output = Path(folder) / "dataset"
            convert(source, output, Projection(**ETS2), test_starts={90000})
            found = {split: sorted(path.stem for path in (output / split).glob("*.npz"))
                     for split in ("train", "validation", "test")}
        self.assertEqual(found["test"], ["frame-90000-1"])
        self.assertEqual(found["validation"], ["frame-1120-8", "frame-1135-9"])
        self.assertEqual(len(found["train"]), 4)

    def test_reads_bgra_color_and_linear_depth(self):
        from capture_format import read_capture
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "frame.nfd"
            rgb8 = np.zeros((32, 48, 3), np.uint8)
            rgb8[..., 0] = 255
            write_capture(path, rgb8, ground_scene())
            frame = read_capture(path)
        self.assertEqual(frame.display.shape, (32, 48, 3))
        np.testing.assert_allclose(frame.display[0, 0], [1, 0, 0])
        self.assertTrue(np.isinf(frame.view_depth[0, 0]))
        self.assertAlmostEqual(frame.view_depth[-1, 0], ground_scene()[-1, 0], delta=1e-3)

    def test_rejects_wrong_magic_and_size(self):
        from capture_format import read_capture
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "frame.nfd"
            path.write_bytes(b"XXXX" + bytes(40))
            with self.assertRaises(ValueError):
                read_capture(path)

    def test_ground_faces_up(self):
        from capture_labels import surface_slope
        slope = surface_slope(ground_scene(), FOV)
        self.assertGreater(slope[-4, 24], 0.95)
        self.assertEqual(slope[2, 24], 0.0)

    def test_facing_drops_toward_the_horizon(self):
        from capture_labels import surface_facing
        facing = surface_facing(ground_scene(), FOV)
        self.assertGreater(facing[-2, 24], facing[-10, 24])
        self.assertTrue(((facing >= 0) & (facing <= 1)).all())
        self.assertEqual(facing[2, 24], 0.0)

    def test_semiautomatic_labels(self):
        from capture_labels import ASPHALT, NONE, UNLABELED, VEGETATION, material_labels
        view = ground_scene()
        display = np.full((32, 48, 3), 0.3)
        display[-6:, :10] = [0.2, 0.45, 0.15]
        view[-2:, 40:] = 1.0
        labels = material_labels(display, view, np.where(np.isinf(view), 0.0, 1.0))
        self.assertEqual(labels[0, 0], NONE)
        self.assertEqual(labels[-8, 24], ASPHALT)
        self.assertEqual(labels[-3, 2], VEGETATION)
        self.assertEqual(labels[-1, 45], UNLABELED)

    def test_converted_frame_feeds_training_loader(self):
        from appearance_dataset import frame_samples
        from capture_dataset import convert
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "capture"
            source.mkdir()
            rgb8 = np.full((32, 48, 3), 80, np.uint8)
            for index in range(5):
                write_capture(source / f"frame-{1000 + 100 * index}-{index}.nfd", rgb8, ground_scene())
            output = Path(folder) / "dataset"
            convert(source, output)
            train = sorted((output / "train").glob("*.npz"))
            validation = sorted((output / "validation").glob("*.npz"))
            self.assertEqual((len(train), len(validation)), (4, 1))
            self.assertTrue((output / "preview" / "frame-1000-0.ppm").exists())
            with np.load(train[0]) as frame:
                self.assertIn("facing", frame.files)
                features, labels, context, targets = frame_samples(frame)
        self.assertGreater(len(labels), 0)
        self.assertEqual(labels.shape[1], 5)


if __name__ == "__main__":
    unittest.main()
