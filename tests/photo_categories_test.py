import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from photo_categories import walk

TREE = {
    "Category:Truck interiors": (["Category:Driving cabs of trucks", "Category:Food truck interiors"], ["File:A.jpg"]),
    "Category:Driving cabs of trucks": (["Category:Steering wheels (trucks)"], ["File:B.jpg", "File:A.jpg"]),
    "Category:Steering wheels (trucks)": ([], ["File:C.jpg"]),
    "Category:Food truck interiors": ([], ["File:D.jpg"]),
}


def members(category):
    return TREE.get(category, ([], []))


class WalkTests(unittest.TestCase):
    def test_collects_files_once_down_to_the_depth(self):
        found = walk(["Category:Truck interiors"], members, depth=1, exclude=())
        self.assertEqual(found, {"File:A.jpg": "Category:Truck interiors", "File:B.jpg": "Category:Driving cabs of trucks",
                                 "File:D.jpg": "Category:Food truck interiors"})

    def test_skips_excluded_subcategories(self):
        found = walk(["Category:Truck interiors"], members, depth=2, exclude=("food truck",))
        self.assertEqual(sorted(found), ["File:A.jpg", "File:B.jpg", "File:C.jpg"])

    def test_visits_each_category_once(self):
        calls = []
        loop = {"Category:X": (["Category:Y"], []), "Category:Y": (["Category:X"], ["File:Y.jpg"])}
        walk(["Category:X"], lambda name: calls.append(name) or loop[name], depth=5, exclude=())
        self.assertEqual(calls, ["Category:X", "Category:Y"])


if __name__ == "__main__":
    unittest.main()
