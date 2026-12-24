import numpy as np

from weather_features import LUMA

NIGHT_SKY = np.array([0.002, 0.003, 0.007])
LAMP_COLORS = np.array([[1.0, 0.78, 0.45], [1.0, 0.95, 0.85], [0.9, 0.95, 1.0]])


def jitter(cells, rng):
    rgb, sky, ground = cells
    return np.clip(rgb * rng.uniform(0.85, 1.15), 0, 1), sky, ground


def gray_sky(rgb, sky, rng, low, high):
    tint = np.array([0.97, 1.0, 1.04]) * rng.uniform(0.97, 1.03, 3)
    level = rng.uniform(low, high)
    noise = rng.uniform(0.95, 1.05, (sky.sum(), 1))
    rgb[sky] = np.clip(level * tint * noise, 0, 1)
    return rgb


def flatten_light(rgb, world, rng):
    mean = rgb[world].mean(axis=0) if world.any() else np.zeros(3)
    flat = mean + (rgb - mean) * rng.uniform(0.35, 0.6)
    luma = (flat @ LUMA)[:, None]
    flat = luma + (flat - luma) * rng.uniform(0.4, 0.7)
    rgb[world] = np.clip(flat[world] * rng.uniform(0.6, 1.0), 0, 1)
    return rgb


def overcast(cells, rng):
    rgb, sky, ground = cells
    rgb = flatten_light(rgb.copy(), ~sky, rng)
    return gray_sky(rgb, sky, rng, 0.45, 0.9), sky, ground


def rain(cells, rng):
    rgb, sky, ground = overcast(cells, rng)
    rgb = gray_sky(rgb, sky, rng, 0.45, 0.95)
    rgb[ground] *= rng.uniform(0.45, 0.7)
    puddles = ground & (rng.random(len(ground)) < rng.uniform(0.03, 0.15))
    reflected = rgb[sky].mean(axis=0) if sky.any() else np.full(3, 0.6)
    rgb[puddles] = np.clip(reflected * rng.uniform(0.2, 0.5, (puddles.sum(), 1)), 0, 1)
    return rgb, sky, ground


def night(cells, rng):
    rgb, sky, ground = cells
    world = ~sky
    mean = rgb[world].mean(axis=0) if world.any() else np.zeros(3)
    rgb = (mean + (rgb - mean) * rng.uniform(0.1, 1.0)) * rng.uniform(0.01, 0.04)
    rgb[sky] = NIGHT_SKY * rng.uniform(0.5, 2.0)
    lamps = world & (rng.random(len(world)) < rng.uniform(0.005, 0.03))
    colors = LAMP_COLORS[rng.integers(len(LAMP_COLORS), size=lamps.sum())]
    rgb[lamps] = colors * rng.uniform(0.75, 1.0, (lamps.sum(), 1))
    return np.clip(rgb, 0, 1), sky, ground
