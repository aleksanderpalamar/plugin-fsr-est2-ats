import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from ab_preference import Verdict, verdict, wilson_interval


class WilsonIntervalTests(unittest.TestCase):
    def test_matches_the_known_interval(self):
        low, high = wilson_interval(81, 100)
        self.assertAlmostEqual(low, 0.7222, places=3)
        self.assertAlmostEqual(high, 0.8749, places=3)

    def test_no_votes_has_no_interval(self):
        self.assertIsNone(wilson_interval(0, 0))


class VerdictTests(unittest.TestCase):
    def test_candidate_wins_only_when_the_whole_interval_is_above_half(self):
        self.assertEqual(verdict(70, 100), Verdict.CANDIDATE)
        self.assertEqual(verdict(55, 100), Verdict.UNDECIDED)
        self.assertEqual(verdict(30, 100), Verdict.BASELINE)

    def test_too_few_votes_are_undecided(self):
        self.assertEqual(verdict(5, 5, minimum=20), Verdict.UNDECIDED)


if __name__ == "__main__":
    unittest.main()
