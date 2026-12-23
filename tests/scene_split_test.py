import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from scene_split import Split, place, split_sessions


def session(start, count, step=15):
    return [f"frame-{start + index * step}-{index + 1}" for index in range(count)]


class SplitSessionTests(unittest.TestCase):
    def test_a_test_session_is_never_used_for_training(self):
        names = session(1000, 5) + session(90000, 4)
        splits = split_sessions(names, test_starts={90000})
        self.assertEqual({splits[name] for name in session(90000, 4)}, {Split.TEST})

    def test_validation_is_the_tail_of_each_session_behind_a_guard(self):
        names = session(1000, 10)
        splits = split_sessions(names, validation_share=0.2, guard=30)
        self.assertEqual([splits[name] for name in names],
                         [Split.TRAIN] * 6 + [Split.SKIP] * 2 + [Split.VALIDATION] * 2)

    def test_training_and_validation_frames_are_never_neighbours(self):
        names = session(1000, 40) + session(50000, 12)
        splits = split_sessions(names, validation_share=0.25, guard=60)
        train = [int(name.split("-")[1]) for name in names if splits[name] == Split.TRAIN]
        validation = [int(name.split("-")[1]) for name in names if splits[name] == Split.VALIDATION]
        self.assertTrue(validation)
        self.assertGreater(min(abs(a - b) for a in train for b in validation), 60)

    def test_frames_without_a_capture_time_are_kept_for_training(self):
        self.assertEqual(split_sessions(["frame-0"]), {"frame-0": Split.TRAIN})


class PlaceTests(unittest.TestCase):
    def test_links_each_frame_into_its_split_folder_and_skips_the_guard(self):
        with tempfile.TemporaryDirectory() as folder:
            source, output = Path(folder) / "source", Path(folder) / "output"
            source.mkdir()
            for name in ("a", "b", "c"):
                (source / f"{name}.npz").write_bytes(name.encode())
            place({"a": Split.TRAIN, "b": Split.TEST, "c": Split.SKIP}, [source], output)
            self.assertEqual((output / "train" / "a.npz").read_bytes(), b"a")
            self.assertTrue((output / "test" / "b.npz").exists())
            self.assertFalse(any(output.rglob("c.npz")))
            card = json.loads((output / "splits.json").read_text())
            self.assertEqual(card, {"train": ["a"], "validation": [], "test": ["b"], "skip": ["c"]})


if __name__ == "__main__":
    unittest.main()
