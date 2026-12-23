import hashlib
from enum import Enum
from pathlib import Path

import numpy as np

from photo_curation import accepted, read_decisions


class PhotoSplit(Enum):
    TRAIN = "train"
    VALIDATION = "validation"
    TEST = "test"


VALIDATION_SHARE = 0.15
TEST_SHARE = 0.15
WEATHER_KINDS = {"sunny": "road-dry", "overcast": "road-dry", "rain": "road-wet"}


def photo_split(name):
    share = int(hashlib.sha256(name.encode()).hexdigest()[:8], 16) / 0xFFFFFFFF
    if share < TEST_SHARE:
        return PhotoSplit.TEST
    if share < TEST_SHARE + VALIDATION_SHARE:
        return PhotoSplit.VALIDATION
    return PhotoSplit.TRAIN


def curated_photos(decisions, folder, split, kinds=None):
    names = accepted(read_decisions(decisions))
    return [Path(folder) / name for name, kind in sorted(names.items())
            if photo_split(name) == split and (kinds is None or kind in kinds)]


def frame_kinds(labels):
    kinds = {}
    for line in Path(labels).read_text(encoding="utf-8").splitlines():
        name, _, weather = line.partition(" ")
        if weather.strip() in WEATHER_KINDS:
            kinds[name] = WEATHER_KINDS[weather.strip()]
    return kinds


def region_pixels(rgb, labels, regions):
    return {region: rgb[labels == region] for region in regions}
