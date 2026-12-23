import torch

from photo_regions import ASPHALT, SKY, VEGETATION
from refine_features import LUMA, RADII, appearance_features, blur, sliced_distance

GAME_REGIONS = {0: ASPHALT, 1: VEGETATION, 4: SKY}
STRUCTURE_RADIUS = 3
TONE_RADIUS = 16
MIN_PIXELS = 64
LEAK_RADIUS = 2
SKY_LABEL = 4
INTERIOR_RADIUS = max(RADII) + 1
HALO_FLOOR = 1e-3
HALO_RADIUS = 4
REGION_SAMPLES = 4096
EPSILON = 1e-3
VARIANCE_FLOOR = 1e-5


def luma(rgb):
    return sum(weight * rgb[:, index:index + 1] for index, weight in enumerate(LUMA))


def structure_loss(output, rgb):
    out, ref = luma(output), luma(rgb)
    out_mean, ref_mean = blur(out, STRUCTURE_RADIUS), blur(ref, STRUCTURE_RADIUS)
    covariance = blur(out * ref, STRUCTURE_RADIUS) - out_mean * ref_mean
    out_var = (blur(out * out, STRUCTURE_RADIUS) - out_mean ** 2).clamp_min(0)
    ref_var = (blur(ref * ref, STRUCTURE_RADIUS) - ref_mean ** 2).clamp_min(0)
    correlation = (covariance + VARIANCE_FLOOR) / torch.sqrt((out_var + VARIANCE_FLOOR) * (ref_var + VARIANCE_FLOOR))
    return (1 - correlation).mean()


def tone_loss(output, rgb):
    coarse = [torch.log(blur(luma(image), TONE_RADIUS) + EPSILON) for image in (output, rgb)]
    return (coarse[0] - coarse[1]).abs().mean()


def appearance_loss(output, material, pools, seed):
    features = appearance_features(output).permute(0, 2, 3, 1)
    generator = torch.Generator().manual_seed(seed)
    distances = []
    for label, region in GAME_REGIONS.items():
        interior = (material == label) & ~boundary_band(material, radius=INTERIOR_RADIUS, label=label)
        pixels = features[interior]
        if len(pixels) < MIN_PIXELS:
            continue
        if len(pixels) > REGION_SAMPLES:
            pixels = pixels[torch.randperm(len(pixels), generator=generator)[:REGION_SAMPLES].to(pixels.device)]
        distances.append(sliced_distance(pixels, pools[region], seed + label))
    return torch.stack(distances).mean() if distances else output.new_zeros(())


def boundary_band(material, radius=LEAK_RADIUS, label=None):
    labels = (material == label).float() if label is not None else material.float()
    side = 2 * radius + 1
    highest = torch.nn.functional.max_pool2d(labels.unsqueeze(1), side, 1, radius)
    lowest = -torch.nn.functional.max_pool2d(-labels.unsqueeze(1), side, 1, radius)
    return (highest != lowest)[:, 0]


def leak_loss(output, rgb, material):
    band = boundary_band(material, label=SKY_LABEL)
    if not band.any():
        return output.new_zeros(())
    return (output - rgb).abs().sum(1)[band].mean()


def halo_ratio(output, rgb, material):
    change = (output - rgb).abs().sum(1)
    ring = boundary_band(material, radius=HALO_RADIUS, label=SKY_LABEL) & ~boundary_band(material, radius=1, label=SKY_LABEL)
    near = ring & (material != SKY_LABEL)
    far = ~boundary_band(material, radius=INTERIOR_RADIUS, label=SKY_LABEL) & (material != SKY_LABEL)
    if not near.any() or not far.any():
        return 1.0
    return float((change[near].mean() + HALO_FLOOR) / (change[far].mean() + HALO_FLOOR))
