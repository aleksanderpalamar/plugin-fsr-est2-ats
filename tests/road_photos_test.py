import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from road_photos import file_name, free_license, series, select, used_credits


def info(license_name, width=2400, height=1350):
    return {"width": width, "height": height,
            "extmetadata": {"LicenseShortName": {"value": license_name}}}


class LicenseTests(unittest.TestCase):
    def test_accepts_only_licenses_without_share_alike_or_noncommercial(self):
        for name in ("CC0", "Public domain", "CC BY 2.0", "CC BY 4.0"):
            self.assertTrue(free_license(info(name)), name)
        for name in ("CC BY-SA 4.0", "CC BY-NC 2.0", "GFDL", ""):
            self.assertFalse(free_license(info(name)), name)


class NamingTests(unittest.TestCase):
    def test_file_name_depends_only_on_the_title(self):
        self.assertEqual(file_name("File:A7.jpg"), file_name("File:A7.jpg"))
        self.assertNotEqual(file_name("File:A7.jpg"), file_name("File:A1.jpg"))
        self.assertTrue(file_name("File:A7.jpg").endswith(".jpg"))


class CreditTests(unittest.TestCase):
    def test_keeps_only_the_photos_used_for_training(self):
        credits = "file\ttitle\tauthor\tlicense\tsource\na.jpg\tFile:A\tAnn\tCC0\thttp://a\nb.jpg\tFile:B\tBob\tCC BY 4.0\thttp://b\n"
        self.assertEqual(used_credits(credits, {"b.jpg"}),
                         "file\ttitle\tauthor\tlicense\tsource\nb.jpg\tFile:B\tBob\tCC BY 4.0\thttp://b\n")


class SelectionTests(unittest.TestCase):
    def test_series_ignores_numbers_and_extension(self):
        self.assertEqual(series("File:711Pililla Highway Road 32.jpg"), series("File:9434Pililla Highway Road 07.jpg"))
        self.assertNotEqual(series("File:A7 near Hamburg.jpg"), series("File:A1 near Bremen.jpg"))

    def test_keeps_landscape_photos_and_caps_each_series(self):
        candidates = {f"File:Same Road {i}.jpg": info("CC0") for i in range(10)}
        candidates["File:Portrait.jpg"] = info("CC0", 900, 1600)
        candidates["File:Small.jpg"] = info("CC0", 800, 600)
        candidates["File:Other Road.jpg"] = info("CC BY 4.0")
        chosen = select(candidates, per_series=3)
        self.assertEqual(len([t for t in chosen if t.startswith("File:Same Road")]), 3)
        self.assertIn("File:Other Road.jpg", chosen)
        self.assertNotIn("File:Portrait.jpg", chosen)
        self.assertNotIn("File:Small.jpg", chosen)


if __name__ == "__main__":
    unittest.main()
