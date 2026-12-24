import numpy as np
import torch
import torch.nn.functional as F
from PIL import Image

from capture_dataset import linear
from photo_regions import ASPHALT, SKY, VEGETATION, label_regions
from refine_features import appearance_features

PHOTO_REGIONS = (ASPHALT, VEGETATION, SKY)


def load_frame(path, scale):
    with np.load(path) as data:
        rgb = torch.from_numpy(data["rgb"]).permute(2, 0, 1)[None]
        rest = [torch.from_numpy(data[key])[None] for key in ("material", "slope", "facing")]
    if scale > 1:
        rgb = F.avg_pool2d(rgb, scale)
        height, width = rgb.shape[-2:]
        rest = [item[:, ::scale, ::scale][:, :height, :width] for item in rest]
    return rgb.half(), rest[0].to(torch.int8), rest[1].half(), rest[2].half()


class GameFrames:
    def __init__(self, paths, kinds, scale=2):
        kept = [path for path in paths if path.stem in kinds]
        self.kinds = [kinds[path.stem] for path in kept]
        self.frames = [load_frame(path, scale) for path in kept]

    def __len__(self):
        return len(self.frames)

    def kind(self, index):
        return self.kinds[index]

    def full(self, index):
        rgb, material, slope, facing = self.frames[index]
        return rgb.float(), material.long(), slope.float(), facing.float()

    def pick(self, generator, kind=None):
        choices = [index for index, item in enumerate(self.kinds) if kind is None or item == kind]
        return choices[int(torch.randint(len(choices), (1,), generator=generator))]

    def crops(self, batch, size, generator):
        kind = self.kind(self.pick(generator))
        parts = [[], [], [], []]
        for _ in range(batch):
            frame = self.full(self.pick(generator, kind))
            height, width = frame[1].shape[-2:]
            y = int(torch.randint(height - size + 1, (1,), generator=generator))
            x = int(torch.randint(width - size + 1, (1,), generator=generator))
            for part, item in zip(parts, frame):
                part.append(item[..., y:y + size, x:x + size])
        return tuple(torch.cat(part) for part in parts), kind


def load_photo(path, width):
    with Image.open(path) as image:
        image = image.convert("RGB")
        image = image.resize((width, round(image.height * width / image.width)), Image.LANCZOS)
        return linear(np.asarray(image, np.float32) / 255)


def photo_pools(paths, width=960, per_region=4000, seed=11):
    generator = torch.Generator().manual_seed(seed)
    pools = {region: [] for region in PHOTO_REGIONS}
    for path in paths:
        rgb = load_photo(path, width)
        labels = torch.from_numpy(label_regions(rgb))
        features = appearance_features(torch.from_numpy(rgb).permute(2, 0, 1)[None])[0].permute(1, 2, 0)
        for region in PHOTO_REGIONS:
            pixels = features[labels == region]
            if len(pixels):
                pools[region].append(pixels[torch.randperm(len(pixels), generator=generator)[:per_region]])
    return {region: torch.cat(items) for region, items in pools.items() if items}
