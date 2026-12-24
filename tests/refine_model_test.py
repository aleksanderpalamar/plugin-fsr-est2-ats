import sys
import unittest
from pathlib import Path

import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from refine_model import INPUTS, MAX_RESIDUAL, RefineNet, model_inputs


def frame(height=32, width=48):
    rgb = torch.rand(2, 3, height, width)
    material = torch.randint(-1, 5, (2, height, width))
    slope = torch.rand(2, height, width) * 2 - 1
    facing = torch.rand(2, height, width)
    return rgb, material, slope, facing


class InputTests(unittest.TestCase):
    def test_inputs_hold_color_one_hot_labels_and_geometry(self):
        rgb, material, slope, facing = frame()
        inputs = model_inputs(rgb, material, slope, facing)
        self.assertEqual(inputs.shape, (2, INPUTS, 32, 48))
        self.assertTrue(torch.equal(inputs[:, 3:9].sum(1), torch.ones(2, 32, 48)))

    def test_without_geometry_only_color_remains(self):
        inputs = model_inputs(*frame(), geometry=False)
        self.assertEqual(float(inputs[:, 3:].abs().sum()), 0.0)


class ModelTests(unittest.TestCase):
    def test_zero_strength_returns_the_frame_unchanged(self):
        rgb, material, slope, facing = frame()
        model = RefineNet(width=8)
        output = model(rgb, model_inputs(rgb, material, slope, facing), strength=0.0)
        self.assertTrue(torch.equal(output, rgb))

    def test_change_is_bounded_and_scales_with_strength(self):
        rgb, material, slope, facing = frame()
        rgb = 0.3 + 0.4 * rgb
        model = RefineNet(width=8, scales=1)
        torch.nn.init.normal_(model.head.weight, std=2.0)
        inputs = model_inputs(rgb, material, slope, facing)
        full = model(rgb, inputs, strength=1.0) - rgb
        half = model(rgb, inputs, strength=0.5) - rgb
        self.assertLessEqual(float(full.abs().max()), MAX_RESIDUAL + 1e-6)
        self.assertGreater(float(full.abs().max()), 0.05)
        self.assertTrue(torch.allclose(half * 2, full, atol=1e-5))

    def test_odd_sizes_keep_the_frame_size(self):
        rgb, material, slope, facing = frame(37, 51)
        output = RefineNet(width=8, scales=3)(rgb, model_inputs(rgb, material, slope, facing), strength=1.0)
        self.assertEqual(output.shape, rgb.shape)


if __name__ == "__main__":
    unittest.main()
