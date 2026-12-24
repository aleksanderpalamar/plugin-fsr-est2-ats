import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from session_perf import game_sessions, summary

HOOK = "[NeuralFX] Swapchain Present and ResizeBuffers hooked"


def window(fps, p95, max_ms=40.0):
    return (f"[NeuralFX] Perf window frames=1200 fps={fps} mean_ms={1000 / fps:.3f} p50_ms=16.666 "
            f"p95_ms={p95} p99_ms=20.0 max_ms={max_ms} low1_fps=30.0 upscale_mode=auto output=1920x1080 vram_mb=3000")


class GameSessionTests(unittest.TestCase):
    def test_each_hook_starts_a_game_session(self):
        text = "\n".join([HOOK, window(60, 16.7), "[NeuralFX] GPU plugin average: 6.5 ms", HOOK, window(40, 30.0)])
        first, second = game_sessions(text)
        self.assertEqual(len(first.windows), 1)
        self.assertEqual(first.gpu_ms, [6.5])
        self.assertEqual(second.windows[0]["fps"], 40.0)


class SummaryTests(unittest.TestCase):
    def test_skips_loading_windows_and_reports_medians(self):
        text = "\n".join([HOOK, window(60, 16.7), window(58, 18.0), window(2, 1000.0, max_ms=2500.0),
                          "[NeuralFX] GPU plugin average: 6.0 ms", "[NeuralFX] GPU plugin average: 8.0 ms"])
        result = summary(game_sessions(text)[0])
        self.assertEqual(result["windows"], 2)
        self.assertAlmostEqual(result["fps"], 59.0)
        self.assertAlmostEqual(result["p95_ms"], 17.35)
        self.assertAlmostEqual(result["gpu_ms"], 7.0)

    def test_session_without_windows_has_no_summary(self):
        self.assertIsNone(summary(game_sessions(HOOK)[0]))


if __name__ == "__main__":
    unittest.main()
