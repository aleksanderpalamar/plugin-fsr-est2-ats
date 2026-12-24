import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from refine_training import TrainConfig
from train_refine import VARIANTS, photo_sources, preview_image, report_table


class SourceTests(unittest.TestCase):
    def test_reads_decision_and_folder_pairs(self):
        with tempfile.TemporaryDirectory() as folder:
            decisions = Path(folder) / "d.tsv"
            decisions.write_text("file\tverdict\tkind\treason\n")
            self.assertEqual(photo_sources([f"{decisions}:{folder}"]), [(decisions, Path(folder))])


class VariantTests(unittest.TestCase):
    def test_ablations_change_one_thing_each(self):
        full = VARIANTS["full"]
        self.assertEqual(VARIANTS["no-geometry"], TrainConfig(**{**full.__dict__, "geometry": False}))
        self.assertEqual(VARIANTS["single-scale"], TrainConfig(**{**full.__dict__, "scales": 1}))


class ReportTests(unittest.TestCase):
    def test_table_lists_each_variant(self):
        results = {"full": {"appearance_gap": 0.1, "baseline_gap": 0.2, "structure": 0.01, "tone": 0.02,
                            "change": 0.03, "finite": True, "seconds": 5.0}}
        table = report_table(results)
        self.assertIn("| full | 0.200 | 0.100 | 50% |", table)

    def test_preview_puts_before_and_after_side_by_side_in_display_space(self):
        before = np.zeros((4, 6, 3), np.float32)
        after = np.ones((4, 6, 3), np.float32)
        image = preview_image(before, after)
        self.assertEqual(image.shape, (4, 12, 3))
        self.assertEqual(image.dtype, np.uint8)
        self.assertEqual(int(image[0, 0, 0]), 0)
        self.assertEqual(int(image[0, 11, 0]), 255)


if __name__ == "__main__":
    unittest.main()
