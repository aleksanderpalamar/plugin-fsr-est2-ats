import unittest
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))


class AppearanceTests(unittest.TestCase):
    def test_validation(self):
        from train_appearance import train, evaluate
        scores = evaluate(train(), 907)
        self.assertGreater(scores["classification"], 0.80)
        self.assertLess(scores["lighting_error_ratio"], 0.55)
        self.assertLess(scores["detail_error_ratio"], 0.65)
        self.assertLess(scores["history_error"], 0.07)
        self.assertGreater(scores["latent_response"], 0.05)

    def test_frame_features(self):
        import numpy as np
        from appearance_dataset import frame_samples
        frame = dict(rgb=np.zeros((3, 3, 3)), material=np.zeros((3, 3), dtype=int),
                     slope=np.zeros((3, 3)), targets=np.zeros((3, 3, 3)))
        frame["rgb"][1, 1] = 0.125
        frame["material"][1, 1] = 1
        frame["material"][0, 0] = -1
        x, y, context, target = frame_samples(frame)
        self.assertEqual(len(target), 8)
        np.testing.assert_allclose(x[3], [0.125, 0.125, 0.125, 0.5])
        np.testing.assert_allclose(context[3, :3], [0.125, 0.5, 0])
        self.assertEqual(y[3, 1], 1)
        frame["material"][1, 1] = 5
        with self.assertRaises(ValueError):
            frame_samples(frame)
        frame["rgb"][1, 1] = np.nan
        frame["material"][1, 1] = 0
        with self.assertRaises(ValueError):
            frame_samples(frame)

    def test_conditional_denoising(self):
        import numpy as np
        from detail_diffusion import denoise
        from train_appearance import fit
        from detail_diffusion import training_pairs
        inputs, target = training_pairs(461, 4096)
        model = fit(*training_pairs(41, 48000), 16, 193)
        prediction = denoise(model, *inputs.T)
        self.assertLess(abs(prediction - target[:, 0]).mean(), 0.55 * abs(inputs[:, 0] - target[:, 0]).mean())
        self.assertGreater(np.std(prediction), 0.06)
