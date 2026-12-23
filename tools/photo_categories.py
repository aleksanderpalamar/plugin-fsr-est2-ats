import json
import time
from pathlib import Path

from road_photos import free_license, query

INFO = {"prop": "imageinfo", "iiprop": "url|size|extmetadata", "iiurlwidth": 1920,
        "iiextmetadatafilter": "LicenseShortName|Artist"}


def walk(roots, members, depth, exclude):
    found, seen = {}, set()
    level = list(roots)
    for _ in range(depth + 1):
        following = []
        for category in level:
            if category in seen or any(word in category.lower() for word in exclude):
                continue
            seen.add(category)
            subcategories, files = members(category)
            for title in files:
                found.setdefault(title, category)
            following += subcategories
        level = following
    return found


def members(category):
    subcategories, files, token = [], [], {}
    while True:
        data = query({"list": "categorymembers", "cmtitle": category, "cmtype": "subcat|file",
                      "cmlimit": 500, **token})
        for member in data.get("query", {}).get("categorymembers", []):
            (subcategories if member["ns"] == 14 else files).append(member["title"])
        time.sleep(2)
        if "continue" not in data:
            return subcategories, files
        token = {"cmcontinue": data["continue"]["cmcontinue"]}


def image_info(titles):
    found = {}
    for start in range(0, len(titles), 50):
        data = query({"titles": "|".join(titles[start:start + 50]), **INFO})
        for page in data.get("query", {}).get("pages", {}).values():
            if "imageinfo" in page:
                found[page["title"]] = page["imageinfo"][0]
        time.sleep(2)
    return found


def survey(path: Path, roots, depth, exclude):
    files = walk(roots, members, depth, exclude)
    info = image_info(sorted(files))
    candidates = {title: dict(details, category=files[title]) for title, details in info.items() if free_license(details)}
    path.write_text(json.dumps(candidates), encoding="utf-8")
    print(f"{len(files)} files, {len(candidates)} with a free license", flush=True)


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="List freely licensed Wikimedia Commons files under curated categories")
    parser.add_argument("output", type=Path)
    parser.add_argument("categories", nargs="+")
    parser.add_argument("--depth", type=int, default=1)
    parser.add_argument("--exclude", nargs="*", default=[])
    args = parser.parse_args()
    survey(args.output, [f"Category:{name}" for name in args.categories], args.depth, [w.lower() for w in args.exclude])
