import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from photo_curation import Decision, accepted, contact_sheet, read_decisions


class ContactSheetTests(unittest.TestCase):
    def test_places_numbered_tiles_in_a_grid(self):
        with tempfile.TemporaryDirectory() as folder:
            paths = []
            for index in range(7):
                path = Path(folder) / f"{index}.jpg"
                Image.new("RGB", (400, 200), (index * 30, 0, 0)).save(path)
                paths.append(path)
            sheet = contact_sheet(paths, columns=3, tile=(120, 80))
        self.assertEqual(sheet.size, (360, 240))
        self.assertEqual(sheet.getpixel((60, 40))[0] // 10, 0)
        self.assertGreater(sheet.getpixel((180, 40))[0], 20)


class DecisionTests(unittest.TestCase):
    def test_reads_decisions_and_keeps_only_accepted_photos(self):
        text = "file\tverdict\tkind\treason\na.jpg\taccept\troad\tmotorway from the cab\nb.jpg\treject\t-\tcar show\n"
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "decisions.tsv"
            path.write_text(text)
            decisions = read_decisions(path)
        self.assertEqual(decisions["b.jpg"], Decision("reject", "-", "car show"))
        self.assertEqual(accepted(decisions), {"a.jpg": "road"})

    def test_rejects_unknown_verdicts(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "decisions.tsv"
            path.write_text("file\tverdict\tkind\treason\na.jpg\tmaybe\troad\tunsure\n")
            with self.assertRaises(ValueError):
                read_decisions(path)


if __name__ == "__main__":
    unittest.main()
