import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from capture_inventory import capture_time, inventory, sessions


class CaptureTimeTests(unittest.TestCase):
    def test_reads_the_time_from_the_capture_name(self):
        self.assertEqual(capture_time("frame-1797970262-1.nfd"), 1797970262)

    def test_rejects_names_without_a_time(self):
        self.assertIsNone(capture_time("notes.txt"))


class SessionTests(unittest.TestCase):
    def test_a_long_gap_starts_a_new_session(self):
        names = ["frame-1000-1", "frame-1015-2", "frame-9000-1", "frame-9015-2", "frame-9030-3"]
        self.assertEqual([len(group) for group in sessions(names, gap=1800)], [2, 3])

    def test_order_follows_time_not_listing(self):
        names = ["frame-9000-1", "frame-1000-1"]
        self.assertEqual(sessions(names, gap=1800), [["frame-1000-1"], ["frame-9000-1"]])


class InventoryTests(unittest.TestCase):
    def test_counts_conditions_per_session_and_marks_unlabeled_frames(self):
        names = ["frame-1000-1.nfd", "frame-1015-2.nfd", "frame-9000-1.nfd"]
        labels = {"frame-1000-1": "sunny", "frame-1015-2": "rain"}
        rows = inventory(names, labels, gap=1800)
        self.assertEqual(rows[0]["frames"], 2)
        self.assertEqual(rows[0]["conditions"], {"sunny": 1, "rain": 1})
        self.assertEqual(rows[1]["conditions"], {"unlabeled": 1})


if __name__ == "__main__":
    unittest.main()
