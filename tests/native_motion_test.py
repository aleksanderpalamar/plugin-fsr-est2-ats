from pathlib import Path
import unittest


class NativeMotion(unittest.TestCase):
    def test_history_requires_engine_vectors(self):
        root = Path(__file__).resolve().parents[1]
        shader = (root / "shaders/neural_motion.hlsl").read_text()
        self.assertNotIn("EstimateMotion(", shader)
        self.assertNotIn("MotionCost(", shader)
        self.assertIn("engine_motion.Load", shader)
        self.assertIn("appearance_history == 0", shader)
        self.assertIn("isfinite", shader)
