from pathlib import Path
from typing import NamedTuple

from PIL import Image, ImageDraw

VERDICTS = ("accept", "reject")
HEADER = "file\tverdict\tkind\treason"


class Decision(NamedTuple):
    verdict: str
    kind: str
    reason: str


def tile_image(path, tile):
    with Image.open(path) as image:
        image = image.convert("RGB")
        image.thumbnail(tile)
        canvas = Image.new("RGB", tile)
        canvas.paste(image, ((tile[0] - image.width) // 2, (tile[1] - image.height) // 2))
    return canvas


def contact_sheet(paths, columns=6, tile=(320, 180)):
    rows = (len(paths) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * tile[0], rows * tile[1]))
    draw = ImageDraw.Draw(sheet)
    for index, path in enumerate(paths):
        x, y = index % columns * tile[0], index // columns * tile[1]
        sheet.paste(tile_image(path, tile), (x, y))
        draw.rectangle((x, y, x + 26, y + 16), fill=(0, 0, 0))
        draw.text((x + 3, y + 2), str(index), fill=(255, 255, 0))
    return sheet


def read_decisions(path):
    decisions = {}
    for line in Path(path).read_text(encoding="utf-8").splitlines()[1:]:
        name, verdict, kind, reason = line.split("\t")
        if verdict not in VERDICTS:
            raise ValueError(f"{name}: unknown verdict {verdict}")
        decisions[name] = Decision(verdict, kind, reason)
    return decisions


def accepted(decisions):
    return {name: decision.kind for name, decision in decisions.items() if decision.verdict == "accept"}


def write_sheets(paths, output, per_sheet=30):
    output.mkdir(parents=True, exist_ok=True)
    for start in range(0, len(paths), per_sheet):
        chunk = paths[start:start + per_sheet]
        number = start // per_sheet
        contact_sheet(chunk).save(output / f"sheet-{number:02d}.jpg", quality=85)
        lines = [f"{index}\t{path.name}" for index, path in enumerate(chunk)]
        (output / f"sheet-{number:02d}.tsv").write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser(description="Write numbered contact sheets for reviewing photos one by one")
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    write_sheets(sorted(args.folder.glob("*.jpg")), args.output)
