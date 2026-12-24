import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from baseline_manifest import MANIFEST, manifest


class ManifestTests(unittest.TestCase):
    def test_lists_every_weight_file_with_its_hash(self):
        with tempfile.TemporaryDirectory() as folder:
            shaders = Path(folder) / "shaders"
            shaders.mkdir()
            (shaders / "a_weights.hlsl").write_text("a")
            (shaders / "other.hlsl").write_text("b")
            self.assertEqual(list(manifest(Path(folder))), ["shaders/a_weights.hlsl"])

    def test_shipped_weights_match_the_frozen_baseline(self):
        frozen = json.loads((ROOT / MANIFEST).read_text(encoding="utf-8"))
        self.assertEqual(manifest(ROOT), frozen)


if __name__ == "__main__":
    unittest.main()
