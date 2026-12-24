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
        self.assertGreater(scores["fresnel_gain"], 0.9 * scores["target_fresnel_gain"])
        self.assertLess(scores["lit_fill"], 0.02)
        self.assertGreater(scores["shadow_fill"], 0.05)
        self.assertLess(abs(scores["texture_mean"]), 0.02)

    def test_physical_targets(self):
        import numpy as np
        from train_appearance import samples
        x, labels, context, targets, _, _ = samples(5, 20000)
        glossy = labels[:, 2:4].any(axis=1)
        grazing = glossy & (context[:, 3] > 0.8 ** 5)
        facing = glossy & (context[:, 3] < 0.2 ** 5)
        self.assertGreater(targets[grazing, 1].mean(), 2.0 * targets[facing, 1].mean())
        lit = context[:, 0] > 0.5
        self.assertEqual(abs(targets[lit, 0]).max(), 0.0)
        self.assertLess(abs(targets[:, 2].mean()), 0.01)

    def test_frame_features(self):
        import numpy as np
        from appearance_dataset import frame_samples
        frame = dict(rgb=np.zeros((3, 3, 3)), material=np.zeros((3, 3), dtype=int),
                     slope=np.zeros((3, 3)), facing=np.full((3, 3), 0.75), targets=np.zeros((3, 3, 3)))
        frame["rgb"][1, 1] = 0.125
        frame["material"][1, 1] = 1
        frame["material"][0, 0] = -1
        x, y, context, target = frame_samples(frame)
        self.assertEqual(len(target), 8)
        np.testing.assert_allclose(x[3], [0.125, 0.125, 0.125, 0.5, 0, 0, 0.125, 0])
        np.testing.assert_allclose(context[3], [0.125, 0.5, 0, 0.25 ** 5])
        self.assertEqual(y[3, 1], 1)
        frame["material"][1, 1] = 5
        with self.assertRaises(ValueError):
            frame_samples(frame)
        frame["rgb"][1, 1] = np.nan
        frame["material"][1, 1] = 0
        with self.assertRaises(ValueError):
            frame_samples(frame)

    def test_load_frames_skips_frames_without_labels(self):
        import tempfile
        from pathlib import Path
        import numpy as np
        from appearance_dataset import load_frames
        def frame(label):
            return dict(rgb=np.full((4, 4, 3), 0.25, np.float32), material=np.full((4, 4), label, np.int32),
                        slope=np.zeros((4, 4), np.float32), facing=np.ones((4, 4), np.float32),
                        targets=np.zeros((4, 4, 3), np.float32))
        with tempfile.TemporaryDirectory() as folder:
            np.savez(Path(folder) / "a-menu.npz", **frame(-1))
            np.savez(Path(folder) / "b-road.npz", **frame(0))
            features, labels, _, _ = load_frames(Path(folder))
            self.assertEqual(len(features), 16)
            self.assertTrue((labels.argmax(1) == 0).all())
            (Path(folder) / "b-road.npz").unlink()
            with self.assertRaises(ValueError):
                load_frames(Path(folder))

    def test_frame_samples_only_cardinal_neighbors(self):
        import numpy as np
        from appearance_dataset import frame_samples
        frame = dict(rgb=np.zeros((3, 3, 3)), material=np.full((3, 3), -1, dtype=int),
                     slope=np.zeros((3, 3)), facing=np.ones((3, 3)), targets=np.zeros((3, 3, 3)))
        frame["material"][1, 1] = 0
        for row, col in np.ndindex(3, 3):
            distance = abs(row - 1) + abs(col - 1)
            if distance == 0:
                continue
            with self.subTest(row=row, col=col):
                frame["rgb"].fill(0)
                frame["rgb"][row, col] = 0.25
                features, _, context, _ = frame_samples(frame)
                expected = 0.25 if distance == 1 else 0.0
                self.assertAlmostEqual(features[0, 3], expected)
                self.assertAlmostEqual(context[0, 1], -expected)

    def test_frame_latent_follows_content(self):
        import numpy as np
        from appearance_dataset import frame_samples
        rng = np.random.default_rng(5)
        image = rng.uniform(0.1, 0.9, (6, 9))
        frames = []
        for offset in (0, 3):
            rgb = np.zeros((6, 12, 3))
            rgb[:, offset:offset + 9] = image[..., None]
            material = np.full((6, 12), -1, dtype=int)
            material[3, offset + 4] = 0
            frames.append(dict(rgb=rgb, material=material, slope=np.zeros((6, 12)),
                               facing=np.ones((6, 12)), targets=np.zeros((6, 12, 3))))
        first, second = (frame_samples(frame)[2][0] for frame in frames)
        self.assertNotEqual(first[1], 0)
        np.testing.assert_allclose(first, second)
    def test_real_frames_train_only_the_classifier(self):
        import numpy as np
        from train_appearance import train, evaluate, samples
        x, labels, context, _, _, _ = samples(3, 6000)
        ground = labels.argmax(1) <= 1
        real = (x[ground], labels[ground], context[ground], np.zeros((ground.sum(), 3)))
        scores = evaluate(train(real), 907)
        self.assertGreater(scores["fresnel_gain"], 2.0)
        self.assertGreater(scores["shadow_fill"], 0.05)

    def test_real_labels_keep_synthetic_paint_and_metal(self):
        import numpy as np
        from train_appearance import classifier_data, samples
        x, labels, context, _, _, _ = samples(3, 2000)
        ground = np.isin(labels.argmax(1), [0, 1, 4])
        mixed_x, mixed_labels = classifier_data((x[ground], labels[ground], context[ground], None))
        present = set(mixed_labels.argmax(1))
        self.assertEqual(present, {0, 1, 2, 3, 4})
        self.assertEqual(mixed_x.shape[1], 8)
        self.assertGreaterEqual(len(mixed_x), ground.sum())

    def test_classifier_features(self):
        import numpy as np
        from train_appearance import samples
        x, labels, _, _, _, _ = samples(9, 4000)
        self.assertEqual(x.shape[1], 8)
        np.testing.assert_allclose(x[:, 5], x[:, :3].max(1) - x[:, :3].min(1))
        self.assertTrue(((x[:, 6] >= 0) & (x[:, 7] >= 0)).all())
        self.assertTrue((x[:, 6] + x[:, 7] <= x[:, 3] + 1e-9).all())

    def test_surfaces_that_were_misclassified(self):
        import numpy as np
        from train_appearance import train, predict
        classifier = train()[0]
        tree = [[0.10, 0.22, 0.06, 0.55, 0.05, 0.16, 0.20, 0.22]]
        cab = [[0.80, 0.80, 0.82, 0.03, 0.0, 0.02, 0.01, 0.01]]
        tree_scores = predict(classifier, np.array(tree))[0]
        cab_scores = predict(classifier, np.array(cab))[0]
        self.assertGreater(tree_scores[1], tree_scores[0])
        self.assertGreater(cab_scores[2], cab_scores[3])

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
