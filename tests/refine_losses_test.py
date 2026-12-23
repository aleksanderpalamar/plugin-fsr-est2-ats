import sys
import unittest
from pathlib import Path

import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from refine_features import FEATURES, appearance_features, blur
from refine_losses import GAME_REGIONS, appearance_loss, boundary_band, halo_ratio, leak_loss, structure_loss, tone_loss


def scene():
    generator = torch.Generator().manual_seed(4)
    return 0.2 + 0.5 * torch.rand(1, 3, 64, 64, generator=generator)


class StructureTests(unittest.TestCase):
    def test_structure_is_kept_by_identity_and_color_shifts_but_not_by_blur(self):
        rgb = scene()
        self.assertLess(float(structure_loss(rgb, rgb)), 1e-4)
        self.assertLess(float(structure_loss(rgb * torch.tensor([1.1, 1.0, 0.9]).view(1, 3, 1, 1), rgb)), 0.02)
        self.assertGreater(float(structure_loss(blur(rgb, 2), rgb)), 0.2)


    def test_clipped_white_and_black_give_finite_gradients(self):
        for level in (0.0, 1.0):
            rgb = torch.full((1, 3, 32, 32), level)
            output = (rgb * 0.9 + 0.05 * torch.rand(1, 1, 32, 32)).requires_grad_(True)
            structure_loss(output, rgb).backward()
            self.assertTrue(torch.isfinite(output.grad).all(), level)


class ToneTests(unittest.TestCase):
    def test_tone_catches_darkening_but_not_fine_texture(self):
        rgb = scene()
        grain = rgb * (1 + 0.1 * torch.randn(1, 1, 64, 64)).clamp(0.5, 1.5)
        self.assertLess(float(tone_loss(grain, rgb)), 0.02)
        self.assertGreater(float(tone_loss(rgb * 0.6, rgb)), 0.3)


class LeakTests(unittest.TestCase):
    def test_band_covers_only_pixels_near_material_borders(self):
        material = torch.zeros(1, 16, 16, dtype=torch.long)
        material[:, :, 8:] = 4
        band = boundary_band(material, radius=2)
        self.assertTrue(band[0, :, 6:10].all())
        self.assertFalse(band[0, :, :6].any())
        self.assertFalse(band[0, :, 10:].any())

    def test_leak_counts_changes_at_borders_and_ignores_changes_inside_regions(self):
        rgb = torch.full((1, 3, 16, 16), 0.4)
        material = torch.zeros(1, 16, 16, dtype=torch.long)
        material[:, :, 8:] = 4
        inside = rgb.clone()
        inside[..., 12:] += 0.2
        edge = rgb.clone()
        edge[..., 7:9] += 0.2
        self.assertEqual(float(leak_loss(inside, rgb, material)), 0.0)
        self.assertGreater(float(leak_loss(edge, rgb, material)), 0.05)


    def test_sky_band_ignores_borders_between_other_materials(self):
        material = torch.zeros(1, 16, 16, dtype=torch.long)
        material[:, :, 5:] = 1
        material[:, :, 11:] = 4
        band = boundary_band(material, radius=1, label=4)
        self.assertTrue(band[0, :, 10:12].all())
        self.assertFalse(band[0, :, :10].any())
        self.assertFalse(band[0, :, 12:].any())


class HaloTests(unittest.TestCase):
    def setUp(self):
        self.rgb = torch.full((1, 3, 32, 64), 0.4)
        self.material = torch.full((1, 32, 64), -1, dtype=torch.long)
        self.material[:, :, 32:] = 4

    def test_uniform_changes_are_not_halos(self):
        sky_paler = self.rgb.clone()
        sky_paler[..., 32:] += 0.1
        everything = self.rgb + 0.05
        self.assertAlmostEqual(halo_ratio(sky_paler, self.rgb, self.material), 1.0, places=3)
        self.assertAlmostEqual(halo_ratio(everything, self.rgb, self.material), 1.0, places=3)

    def test_changes_on_objects_next_to_the_sky_are_halos(self):
        halo = self.rgb.clone()
        halo[..., 29:32] += 0.1
        self.assertGreater(halo_ratio(halo, self.rgb, self.material), 5.0)


class AppearanceTests(unittest.TestCase):
    def test_appearance_prefers_output_closer_to_the_photo_regions(self):
        rgb = scene()
        material = torch.zeros(1, 64, 64, dtype=torch.long)
        material[:, :32] = 1
        warm = rgb * torch.tensor([1.3, 1.0, 0.7]).view(1, 3, 1, 1)
        features = appearance_features(warm)[0].permute(1, 2, 0)
        pools = {GAME_REGIONS[0]: features[32:].reshape(-1, FEATURES), GAME_REGIONS[1]: features[:32].reshape(-1, FEATURES)}
        self.assertLess(float(appearance_loss(warm, material, pools, seed=1)), float(appearance_loss(rgb, material, pools, seed=1)))

    def test_pixels_near_region_borders_do_not_count(self):
        rgb = scene()
        material = torch.zeros(1, 64, 64, dtype=torch.long)
        material[:, :, 32:] = 4
        pools = {region: torch.randn(500, FEATURES) for region in GAME_REGIONS.values()}
        edged = rgb.clone()
        edged[..., 31:33] = 0.95
        self.assertAlmostEqual(float(appearance_loss(edged, material, pools, seed=1)),
                               float(appearance_loss(rgb, material, pools, seed=1)), places=5)

    def test_regions_without_pixels_are_skipped(self):
        rgb = scene()
        material = torch.full((1, 64, 64), -1, dtype=torch.long)
        pools = {region: torch.randn(100, FEATURES) for region in GAME_REGIONS.values()}
        self.assertEqual(float(appearance_loss(rgb, material, pools, seed=1)), 0.0)


if __name__ == "__main__":
    unittest.main()
