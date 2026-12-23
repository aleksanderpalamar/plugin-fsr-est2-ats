import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np
import torch
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from photo_regions import ASPHALT, SKY, VEGETATION
from refine_data import GameFrames, photo_pools
from refine_features import FEATURES


def write_frame(path, height=40, width=60):
    rgb = np.random.default_rng(1).random((height, width, 3), dtype=np.float32)
    material = np.zeros((height, width), np.int32)
    material[: height // 2] = 4
    np.savez_compressed(path, rgb=rgb, material=material, slope=np.zeros((height, width), np.float32),
                        facing=np.ones((height, width), np.float32))


class GameFrameTests(unittest.TestCase):
    def test_crops_are_aligned_halves_of_the_frames(self):
        with tempfile.TemporaryDirectory() as folder:
            write_frame(Path(folder) / "a.npz")
            frames = GameFrames(sorted(Path(folder).glob("*.npz")), {"a": "road-dry"}, scale=2)
            (rgb, material, slope, facing), kind = frames.crops(batch=3, size=16, generator=torch.Generator().manual_seed(2))
        self.assertEqual(kind, "road-dry")
        self.assertEqual(rgb.shape, (3, 3, 16, 16))
        self.assertEqual(material.shape, (3, 16, 16))
        self.assertEqual(slope.shape, facing.shape)
        self.assertTrue(set(material.unique().tolist()) <= {0, 4})
        self.assertEqual(frames.full(0)[0].shape, (1, 3, 20, 30))


    def test_frames_without_a_kind_are_left_out_and_batches_share_one_kind(self):
        with tempfile.TemporaryDirectory() as folder:
            for name in ("a", "b", "c"):
                write_frame(Path(folder) / f"{name}.npz")
            frames = GameFrames(sorted(Path(folder).glob("*.npz")), {"a": "road-dry", "b": "road-wet"}, scale=2)
            self.assertEqual(len(frames), 2)
            self.assertEqual([frames.kind(index) for index in range(2)], ["road-dry", "road-wet"])
            generator = torch.Generator().manual_seed(3)
            seen = {frames.crops(batch=2, size=8, generator=generator)[1] for _ in range(20)}
        self.assertEqual(seen, {"road-dry", "road-wet"})


class PoolTests(unittest.TestCase):
    def test_pools_hold_features_of_sky_road_and_vegetation(self):
        image = np.zeros((90, 160, 3), np.uint8)
        image[:30] = (120, 170, 235)
        image[30:55] = (40, 140, 40)
        image[55:] = (110, 110, 112)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "photo.jpg"
            Image.fromarray(image).save(path, quality=95)
            pools = photo_pools([path], width=160, per_region=50)
        self.assertEqual(set(pools), {ASPHALT, VEGETATION, SKY})
        for pool in pools.values():
            self.assertEqual(pool.shape[1], FEATURES)
            self.assertGreater(len(pool), 0)


if __name__ == "__main__":
    unittest.main()
