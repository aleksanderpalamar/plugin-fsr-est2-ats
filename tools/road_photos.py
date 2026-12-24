import hashlib
import json
import re
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

FREE = re.compile(r"^(CC0|Public domain|CC BY [0-9.]+)$", re.I)
HEADERS = {"User-Agent": "photo-dataset-script/1.0"}
API = "https://commons.wikimedia.org/w/api.php"


def license_name(info):
    return info["extmetadata"].get("LicenseShortName", {}).get("value", "").strip()


def free_license(info):
    return bool(FREE.match(license_name(info)))


def series(title):
    name = re.sub(r"\.[a-z]+$", "", title.lower())
    return re.sub(r"[\d\W_]+", " ", name).strip()


def select(candidates, per_series=6, min_width=1920):
    counts = {}
    chosen = []
    for title in sorted(candidates):
        info = candidates[title]
        if not free_license(info) or info["width"] < min_width or info["width"] <= info["height"]:
            continue
        key = series(title)
        if counts.get(key, 0) >= per_series:
            continue
        counts[key] = counts.get(key, 0) + 1
        chosen.append(title)
    return chosen


def file_name(title):
    return "photo-" + hashlib.sha1(title.encode()).hexdigest()[:12] + ".jpg"


def credit(title, info):
    artist = re.sub(r"<[^>]+>", "", info["extmetadata"].get("Artist", {}).get("value", "")).strip()
    return "\t".join((title, artist or "unknown", license_name(info), info["descriptionurl"]))


def query(params, attempts=8):
    url = API + "?" + urllib.parse.urlencode({"format": "json", "action": "query", **params})
    for attempt in range(attempts):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=HEADERS), timeout=30) as response:
                data = json.load(response)
            if "error" not in data:
                return data
        except urllib.error.HTTPError as error:
            if error.code != 429:
                raise
        time.sleep(20)
    return {}


def search(text, limit=400):
    found, offset = {}, 0
    while offset < limit:
        data = query({"generator": "search", "gsrsearch": f"filetype:bitmap {text}", "gsrnamespace": 6,
                      "gsrlimit": 50, "gsroffset": offset, "prop": "imageinfo",
                      "iiprop": "url|size|extmetadata", "iiurlwidth": 1920,
                      "iiextmetadatafilter": "LicenseShortName|Artist"})
        for page in data.get("query", {}).get("pages", {}).values():
            found[page["title"]] = page["imageinfo"][0]
        time.sleep(3)
        if "continue" not in data:
            return found
        offset = data["continue"]["gsroffset"]
    return found


def survey(path: Path, texts):
    candidates = json.loads(path.read_text()) if path.exists() else {}
    for text in texts:
        found = {title: info for title, info in search(text).items() if free_license(info)}
        candidates.update(found)
        path.write_text(json.dumps(candidates))
        print(f"{text}: {len(found)} free, {len(candidates)} total", flush=True)


def used_credits(text, used):
    header, *rows = text.splitlines()
    kept = [row for row in rows if row.split("\t", 1)[0] in used]
    return "\n".join([header, *kept]) + "\n"


def fetch(url, path, attempts=6):
    for _ in range(attempts):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers=HEADERS), timeout=60) as response:
                path.write_bytes(response.read())
            time.sleep(2)
            return True
        except urllib.error.HTTPError as error:
            if error.code != 429:
                return False
            time.sleep(30)
        except OSError:
            time.sleep(10)
    return False


def download(candidates, output: Path, per_series=6):
    output.mkdir(parents=True, exist_ok=True)
    credits = []
    for title in select(candidates, per_series):
        info = candidates[title]
        path = output / file_name(title)
        if not path.exists() and not fetch(info["thumburl"], path):
            print(f"skipped {title}", flush=True)
            continue
        credits.append(f"{path.name}\t{credit(title, info)}")
    (output / "CREDITS.tsv").write_text("file\ttitle\tauthor\tlicense\tsource\n" + "\n".join(credits) + "\n",
                                        encoding="utf-8")
    return len(credits)


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser()
    parser.add_argument("command", choices=("survey", "download"))
    parser.add_argument("candidates", type=Path)
    parser.add_argument("arguments", nargs="+")
    args = parser.parse_args()
    if args.command == "survey":
        survey(args.candidates, args.arguments)
    else:
        print(download(json.loads(args.candidates.read_text()), Path(args.arguments[0])))
