import sys
import unittest
from pathlib import Path

import torch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from refine_eval import evaluate
from refine_features import FEATURES, appearance_features
from refine_losses import GAME_REGIONS
from refine_training import TrainConfig, train


class Frames:
    def __init__(self):
        generator = torch.Generator().manual_seed(5)
        self.rgb = 0.2 + 0.4 * torch.rand(2, 3, 48, 48, generator=generator)
        self.material = torch.zeros(2, 48, 48, dtype=torch.long)
        self.material[:, :24] = 4

    def __len__(self):
        return 2

    def full(self, index):
        return (self.rgb[index:index + 1], self.material[index:index + 1],
                torch.zeros(1, 48, 48), torch.ones(1, 48, 48))

    def kind(self, index):
        return "road-dry"

    def crops(self, batch, size, generator):
        parts = self.rgb[:, :, :size, :size], self.material[:, :size, :size], torch.zeros(2, size, size), torch.ones(2, size, size)
        return parts, "road-dry"


def warm_pools(frames):
    warm = appearance_features(frames.rgb * torch.tensor([1.25, 1.0, 0.75]).view(1, 3, 1, 1))
    pixels = warm.permute(0, 2, 3, 1).reshape(-1, FEATURES)
    return {"road-dry": {region: pixels for region in GAME_REGIONS.values()}}


class TrainingTests(unittest.TestCase):
    def test_training_moves_the_appearance_towards_the_photos_and_keeps_structure(self):
        frames = Frames()
        pools = warm_pools(frames)
        config = TrainConfig(width=8, steps=120, batch=2, size=32, learning_rate=3e-3)
        model, history = train(config, frames, pools, torch.device("cpu"))
        result = evaluate(model, frames, pools, torch.device("cpu"), config)
        self.assertLess(result["appearance_gap"], result["baseline_gap"])
        self.assertLess(result["structure"], 0.1)
        self.assertTrue(result["finite"])
        self.assertIn("leak", result)
        self.assertEqual(len(history), config.steps)


if __name__ == "__main__":
    unittest.main()
