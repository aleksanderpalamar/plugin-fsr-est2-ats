import sys
import tempfile
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

SKY_BLUE = np.array([0.25, 0.45, 0.95])
SKY_GRAY = np.array([0.70, 0.72, 0.75])


def frame(sky, ground, world=(0.3, 0.3, 0.3), height=72, width=128):
    rgb = np.empty((height, width, 3), np.float32)
    material = np.full((height, width), -1, np.int32)
    slope = np.zeros((height, width), np.float32)
    rgb[: height // 3] = sky
    material[: height // 3] = 4
    rgb[height // 3: height // 2] = world
    rgb[height // 2:] = ground
    slope[height // 2:] = 1.0
    return dict(rgb=rgb, material=material, slope=slope)


class WeatherFeatureTests(unittest.TestCase):
    def test_cells_sample_pixel_centers(self):
        from weather_features import cell_pixels
        rows, columns = cell_pixels(72, 128)
        self.assertEqual((len(rows), len(columns)), (36, 64))
        self.assertEqual((rows[0], rows[-1], columns[0], columns[-1]), (1, 71, 1, 127))

    def test_features_describe_sky_and_ground(self):
        from weather_features import NAMES, frame_features
        sunny = frame(SKY_BLUE, (0.18, 0.18, 0.18))
        sunny["rgb"][-12:, :64] = 0.02
        values = dict(zip(NAMES, frame_features(sunny)))
        self.assertAlmostEqual(values["sky_fraction"], 1 / 3, places=2)
        self.assertGreater(values["sky_saturation"], 0.6)
        self.assertGreater(values["sky_blue"], 0.6)
        self.assertGreater(values["ground_contrast"], 0.3)
        self.assertLess(values["ground_highlights"], 0.05)

    def test_puddles_are_ground_highlights(self):
        from weather_features import NAMES, frame_features
        wet = frame(SKY_GRAY, (0.08, 0.08, 0.08))
        wet["rgb"][-4:] = SKY_GRAY * 0.9
        values = dict(zip(NAMES, frame_features(wet)))
        self.assertGreater(values["ground_highlights"], 0.08)

    def test_night_counts_bright_lights(self):
        from weather_features import NAMES, frame_features
        night = frame((0.002, 0.003, 0.008), (0.01, 0.01, 0.01), world=(0.01, 0.01, 0.012))
        night["rgb"][30:33, 10:20] = (1.0, 0.8, 0.5)
        values = dict(zip(NAMES, frame_features(night)))
        self.assertGreater(values["bright_fraction"], 0.0)
        self.assertLess(values["world_luma"], -0.5)


class WeatherTrainingTests(unittest.TestCase):
    def test_augmented_conditions_are_learned(self):
        from train_weather import CONDITIONS, augment, evaluate, train
        rng = np.random.default_rng(3)
        frames = []
        for index in range(6):
            sunny = frame(SKY_BLUE * rng.uniform(0.9, 1.1), (0.2, 0.2, 0.2))
            sunny["rgb"][-10:, : 40 + index * 8] = 0.03
            frames.append((sunny, CONDITIONS.index("sunny")))
        features, labels = augment(frames, seed=4)
        self.assertEqual(set(labels), set(range(len(CONDITIONS))))
        model = train(features, labels, seed=5)
        accuracy = evaluate(model, *augment(frames, seed=9))
        self.assertGreater(min(accuracy.values()), 0.8)

    def test_prediction_is_a_distribution(self):
        from train_weather import predict, train
        rng = np.random.default_rng(1)
        features = rng.normal(size=(64, 8))
        labels = rng.integers(4, size=64)
        probabilities = predict(train(features, labels, seed=2, steps=50), features)
        np.testing.assert_allclose(probabilities.sum(axis=1), 1.0, rtol=1e-6)

    def test_export_writes_hlsl_function(self):
        from train_weather import export, train, HIDDEN
        rng = np.random.default_rng(1)
        model = train(rng.normal(size=(32, 8)), rng.integers(4, size=32), seed=2, steps=10)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "weather_weights.hlsl"
            export(model, path)
            text = path.read_text()
        self.assertIn("float4 WeatherLogits(float4 x0, float4 x1)", text)
        self.assertEqual(text.count("float4 h"), HIDDEN // 4)

    def test_menu_frames_are_skipped(self):
        from train_weather import labeled_frames
        with tempfile.TemporaryDirectory() as folder:
            np.savez(Path(folder) / "frame-1.npz", **frame(SKY_BLUE, (0.2, 0.2, 0.2)))
            np.savez(Path(folder) / "frame-2.npz", **frame(SKY_BLUE, (0.2, 0.2, 0.2)))
            (Path(folder) / "labels.txt").write_text("frame-1 sunny\nframe-2 menu\n")
            frames = labeled_frames(Path(folder), Path(folder) / "labels.txt")
        self.assertEqual([label for _, label in frames], [0])


if __name__ == "__main__":
    unittest.main()
