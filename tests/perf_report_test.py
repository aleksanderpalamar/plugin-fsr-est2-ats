from pathlib import Path
from sys import path
from unittest import TestCase, main

path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from perf_report import parse, table

OFF = "[NeuralFX] Perf window frames=1200 fps={fps} mean_ms=10.000 p50_ms=9.000 p95_ms={p95} p99_ms={p99} max_ms=40.000 low1_fps={low} upscale_mode=off upscale_quality=custom output=1920x1080 vram_mb=3000"
AUTO = "[NeuralFX] Perf window frames=1200 fps={fps} mean_ms=8.000 p50_ms=7.000 p95_ms={p95} p99_ms={p99} max_ms=30.000 low1_fps={low} upscale_mode=auto upscale_quality=quality output=1920x1080 vram_mb=3500"
SESSION = "[NeuralFX] Upscale: session active status=ready reason=fallback provider=3.1.6 render=1280x720 output=1920x1080"
COST = "[NeuralFX] Upscale cpu_cost frames={frames} mean_ms={mean} max_ms={max}"


class PerfReportTest(TestCase):
    def test_groups_by_mode_profile_and_render(self):
        lines = [
            OFF.format(fps=90, p95=12, p99=20, low=50),
            OFF.format(fps=100, p95=11, p99=18, low=60),
            OFF.format(fps=110, p95=10, p99=16, low=70),
            SESSION,
            AUTO.format(fps=100, p95=9, p99=15, low=60),
            AUTO.format(fps=140, p95=8, p99=12, low=80),
            COST.format(frames=600, mean=1.5, max=4.0),
        ]
        groups = parse(lines)
        self.assertEqual(list(groups), [("off", "custom", "native", "1920x1080"), ("auto", "quality", "1280x720", "1920x1080")])
        off, auto = groups.values()
        self.assertEqual(len(off["windows"]), 2)
        self.assertEqual(len(auto["windows"]), 1)

    def test_warmup_window_is_skipped(self):
        groups = parse([OFF.format(fps=10, p95=1, p99=1, low=1), OFF.format(fps=100, p95=1, p99=1, low=1)])
        window = next(iter(groups.values()))["windows"]
        self.assertEqual([item["fps"] for item in window], ["100"])
        self.assertEqual(len(parse([OFF.format(fps=10, p95=1, p99=1, low=1)], skip_first=0)), 1)

    def test_table_reports_means_extremes_and_cost(self):
        lines = [SESSION, AUTO.format(fps=1, p95=1, p99=1, low=1), AUTO.format(fps=100, p95=8, p99=12, low=80),
                 COST.format(frames=600, mean=1.0, max=3.0), AUTO.format(fps=140, p95=10, p99=16, low=60),
                 COST.format(frames=600, mean=2.0, max=5.0)]
        text = table(parse(lines))
        last = text.splitlines()[-1].split()
        self.assertEqual(last[:5], ["auto", "quality", "1280x720", "1920x1080", "2"])
        self.assertEqual(last[5:], ["120.0", "60.0", "9.00", "16.00", "1.50", "5.00", "3500"])

    def test_empty_log_has_no_groups(self):
        self.assertEqual(len(parse(["[NeuralFX] Upscale summary outputs=600"])), 0)


if __name__ == "__main__":
    main()
