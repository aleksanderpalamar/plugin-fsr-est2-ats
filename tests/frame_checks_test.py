import sys
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from frame_checks import frame_problems


def frame(height=4, width=6):
    return dict(rgb=np.full((height, width, 3), 0.2, np.float32), material=np.zeros((height, width), np.int32),
                slope=np.zeros((height, width), np.float32), facing=np.full((height, width), 0.5, np.float32))


class FrameProblemTests(unittest.TestCase):
    def test_a_clean_frame_has_no_problem(self):
        self.assertEqual(frame_problems(frame()), [])

    def test_reports_non_finite_and_out_of_range_values(self):
        broken = frame()
        broken["rgb"][0, 0, 0] = np.nan
        broken["slope"][0, 0] = 1.5
        broken["facing"][1, 1] = -0.1
        self.assertEqual(frame_problems(broken), ["rgb not finite", "slope outside -1..1", "facing outside 0..1"])

    def test_reports_unknown_material_labels(self):
        broken = frame()
        broken["material"][0, 0] = 7
        self.assertEqual(frame_problems(broken), ["material label outside -1..4"])

    def test_reports_attributes_not_aligned_with_color(self):
        broken = frame()
        broken["slope"] = np.zeros((3, 6), np.float32)
        self.assertEqual(frame_problems(broken), ["slope not aligned with rgb"])

    def test_reports_missing_attributes(self):
        broken = frame()
        del broken["facing"]
        self.assertEqual(frame_problems(broken), ["facing missing"])


if __name__ == "__main__":
    unittest.main()
