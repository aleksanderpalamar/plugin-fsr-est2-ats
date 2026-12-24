import sys
import unittest
from pathlib import Path

import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from refine_features import FEATURES, appearance_features, sliced_distance


class FeatureTests(unittest.TestCase):
    def test_features_ignore_exposure(self):
        rgb = torch.rand(1, 3, 32, 32) * 0.5 + 0.1
        brighter = appearance_features(rgb * 1.6)
        self.assertEqual(brighter.shape, (1, FEATURES, 32, 32))
        self.assertTrue(torch.allclose(appearance_features(rgb), brighter, atol=0.02))

    def test_features_see_texture_and_color(self):
        flat = torch.full((1, 3, 32, 32), 0.3)
        grainy = flat * (1 + 0.3 * torch.randn(1, 1, 32, 32)).clamp(0.2, 2)
        warm = flat * torch.tensor([1.3, 1.0, 0.7]).view(1, 3, 1, 1)
        base = appearance_features(flat)
        self.assertGreater((appearance_features(grainy) - base)[:, 3:].abs().mean(), 0.05)
        self.assertGreater((appearance_features(warm) - base)[:, :2].abs().mean(), 0.1)


class DistanceTests(unittest.TestCase):
    def test_distance_is_zero_for_the_same_distribution_and_grows_with_a_shift(self):
        generator = torch.Generator().manual_seed(3)
        samples = torch.randn(4000, FEATURES, generator=generator)
        same = sliced_distance(samples[:2000], samples[2000:], seed=1)
        shifted = sliced_distance(samples[:2000], samples[2000:] + 0.5, seed=1)
        self.assertLess(same, 0.08)
        self.assertGreater(shifted, 0.2)

    def test_distance_has_gradients(self):
        source = torch.randn(300, FEATURES, requires_grad=True)
        sliced_distance(source, torch.randn(500, FEATURES), seed=2).backward()
        self.assertTrue(torch.isfinite(source.grad).all())


if __name__ == "__main__":
    unittest.main()
