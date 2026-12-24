import numpy as np

ASPHALT, VEGETATION, SKY, OTHER, CABIN = range(5)
OUTSIDE = -1
WINDOW_LIGHT = 0.85
MIN_CABIN = 0.5
MIN_SKY = 0.08
MIN_ASPHALT = 0.1
MIN_COLOR = 0.02
LUMA = np.array([0.2126, 0.7152, 0.0722], np.float32)


def local_contrast(luma, radius=2):
    padded = np.pad(luma, radius, mode="edge")
    total = np.cumsum(np.cumsum(np.pad(padded, ((1, 0), (1, 0))), 0), 1)
    side = 2 * radius + 1
    height, width = luma.shape
    box = (total[side:side + height, side:side + width] - total[:height, side:side + width]
           - total[side:side + height, :width] + total[:height, :width]) / side ** 2
    return np.abs(luma - box)


def label_regions(rgb):
    height = rgb.shape[0]
    display = np.power(np.clip(rgb, 0, 1), 1 / 2.2)
    brightest = display.max(-1)
    saturation = (brightest - display.min(-1)) / np.maximum(brightest, 1e-6)
    light = display @ LUMA
    row = (np.arange(height, dtype=np.float32)[:, None] + 0.5) / height
    red, green, blue = np.moveaxis(rgb, -1, 0)
    smooth = local_contrast(light) < 0.03
    bluish = (blue > red * 1.1) & (blue > green * 0.95) & (saturation > 0.1) & (light > 0.35)
    bright_gray = (saturation < 0.15) & (light > 0.6)
    sky = (row < 0.6) & smooth & (bluish | bright_gray)
    vegetation = (green > red * 1.1) & (green > blue * 1.1) & (saturation > 0.15)
    asphalt = (row > 0.45) & (saturation < 0.15) & (light > 0.08) & (light < 0.75)
    labels = np.full(light.shape, OTHER, np.int32)
    labels[asphalt] = ASPHALT
    labels[vegetation] = VEGETATION
    labels[sky] = SKY
    return labels


def road_view(labels, rgb):
    if (labels == SKY).mean() < MIN_SKY or (labels == ASPHALT).mean() < MIN_ASPHALT:
        return False
    return float((rgb.max(-1) - rgb.min(-1)).mean()) >= MIN_COLOR


def label_interior(rgb):
    outside = np.isin(label_regions(rgb), (SKY, VEGETATION))
    window = np.power(np.clip(rgb, 0, 1), 1 / 2.2) @ LUMA > WINDOW_LIGHT
    return np.where(outside | window, OUTSIDE, CABIN).astype(np.int32)


def cabin_view(labels):
    return (labels == CABIN).mean() >= MIN_CABIN
