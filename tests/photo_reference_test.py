import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from photo_reference import PhotoSplit, curated_photos, frame_kinds, photo_split, region_pixels


class SplitTests(unittest.TestCase):
    def test_split_depends_only_on_the_name_and_keeps_the_shares(self):
        names = [f"photo-{index:04d}.jpg" for index in range(2000)]
        splits = [photo_split(name) for name in names]
        self.assertEqual(splits, [photo_split(name) for name in names])
        shares = {split: splits.count(split) / len(names) for split in PhotoSplit}
        self.assertAlmostEqual(shares[PhotoSplit.TRAIN], 0.7, delta=0.04)
        self.assertAlmostEqual(shares[PhotoSplit.VALIDATION], 0.15, delta=0.03)
        self.assertAlmostEqual(shares[PhotoSplit.TEST], 0.15, delta=0.03)


class CuratedTests(unittest.TestCase):
    def test_lists_only_accepted_photos_of_the_split(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            names = [f"photo-{index:04d}.jpg" for index in range(40)]
            rows = [f"{name}\t{'accept' if index % 2 else 'reject'}\troad\twhy" for index, name in enumerate(names)]
            (root / "decisions.tsv").write_text("file\tverdict\tkind\treason\n" + "\n".join(rows) + "\n")
            found = curated_photos(root / "decisions.tsv", root, PhotoSplit.TRAIN)
        expected = [root / name for index, name in enumerate(names)
                    if index % 2 and photo_split(name) == PhotoSplit.TRAIN]
        self.assertEqual(found, expected)


class KindTests(unittest.TestCase):
    def test_filters_accepted_photos_by_kind(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            names = [f"photo-{index:04d}.jpg" for index in range(60)]
            rows = [f"{name}\taccept\t{'road-wet' if index % 3 == 0 else 'road-dry'}\twhy" for index, name in enumerate(names)]
            (root / "d.tsv").write_text("file\tverdict\tkind\treason\n" + "\n".join(rows) + "\n")
            wet = curated_photos(root / "d.tsv", root, PhotoSplit.TRAIN, kinds={"road-wet"})
        self.assertTrue(wet)
        self.assertTrue(all(int(path.stem[-4:]) % 3 == 0 for path in wet))

    def test_maps_game_weather_to_photo_kinds_and_leaves_the_rest_out(self):
        text = "frame-1-1 sunny\nframe-2-2 overcast\nframe-3-3 rain\nframe-4-4 night\nframe-5-5 menu\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "labels.txt"
            path.write_text(text)
            kinds = frame_kinds(path)
        self.assertEqual(kinds, {"frame-1-1": "road-dry", "frame-2-2": "road-dry", "frame-3-3": "road-wet"})


class RegionTests(unittest.TestCase):
    def test_collects_pixels_of_each_region(self):
        rgb = np.zeros((4, 4, 3), np.float32)
        rgb[:2] = 0.5
        labels = np.zeros((4, 4), np.int32)
        labels[2:] = 1
        pixels = region_pixels(rgb, labels, regions=(0, 1, 2))
        self.assertEqual(pixels[0].shape, (8, 3))
        self.assertTrue(np.all(pixels[0] == 0.5))
        self.assertTrue(np.all(pixels[1] == 0))
        self.assertEqual(pixels[2].shape, (0, 3))


if __name__ == "__main__":
    unittest.main()
