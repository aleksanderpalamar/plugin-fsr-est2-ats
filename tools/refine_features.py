import torch
import torch.nn.functional as F

FEATURES = 5
EPSILON = 1e-3
LUMA = (0.2126, 0.7152, 0.0722)
RADII = (2, 8)


def blur(image, radius):
    side = 2 * radius + 1
    return F.avg_pool2d(F.pad(image, (radius,) * 4, mode="replicate"), side, stride=1)


def appearance_features(rgb):
    rgb = rgb.clamp_min(0) + EPSILON
    luma = sum(weight * rgb[:, index:index + 1] for index, weight in enumerate(LUMA))
    red_green = torch.log(rgb[:, 0:1] / rgb[:, 1:2])
    blue_green = torch.log(rgb[:, 2:3] / rgb[:, 1:2])
    saturation = 1 - rgb.amin(1, keepdim=True) / rgb.amax(1, keepdim=True)
    contrasts = [torch.log(luma / blur(luma, radius)) for radius in RADII]
    return torch.cat([red_green, blue_green, saturation, *contrasts], 1)


def sliced_distance(source, target, seed, directions=32, samples=1024):
    generator = torch.Generator().manual_seed(seed)
    axes = torch.randn(source.shape[1], directions, generator=generator).to(source)
    axes = axes / axes.norm(dim=0, keepdim=True)
    quantiles = torch.linspace(0.02, 0.98, min(samples, len(source), len(target)), device=source.device)
    source_q = torch.quantile(source @ axes, quantiles, dim=0)
    target_q = torch.quantile(target @ axes, quantiles, dim=0)
    return (source_q - target_q).abs().mean()
