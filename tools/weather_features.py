import numpy as np

GRID_COLUMNS, GRID_ROWS = 64, 36
SKY_LABEL = 4
GROUND_SLOPE = 0.8
HIGHLIGHT_RATIO = 3.0
HIGHLIGHT_SATURATION = 0.3
LUMA = np.array([0.2126, 0.7152, 0.0722])
NAMES = ("sky_fraction", "sky_luma", "sky_saturation", "sky_blue",
         "world_luma", "ground_contrast", "bright_fraction", "ground_highlights")


def cell_pixels(height, width):
    rows = np.floor((np.arange(GRID_ROWS) + 0.5) * height / GRID_ROWS).astype(int)
    columns = np.floor((np.arange(GRID_COLUMNS) + 0.5) * width / GRID_COLUMNS).astype(int)
    return rows, columns


def sample_cells(frame):
    rows, columns = cell_pixels(*frame["rgb"].shape[:2])
    grid = np.ix_(rows, columns)
    rgb = np.asarray(frame["rgb"], np.float64)[grid].reshape(-1, 3)
    sky = (np.asarray(frame["material"])[grid] == SKY_LABEL).reshape(-1)
    ground = ((np.asarray(frame["slope"])[grid] > GROUND_SLOPE).reshape(-1)) & ~sky
    return rgb, sky, ground


def log_luma(value):
    return np.log2(value + 1e-3) / 10.0


def mean(values, mask, empty=0.0):
    return float(values[mask].mean(axis=0)) if mask.any() else empty


def features(rgb, sky, ground):
    luma = rgb @ LUMA
    brightest = rgb.max(axis=1)
    saturation = (brightest - rgb.min(axis=1)) / np.maximum(brightest, 1e-3)
    blue = (rgb[:, 2] - rgb[:, 0]) / np.maximum(brightest, 1e-3)
    world = ~sky
    sky_luma = mean(luma, sky)
    world_luma = mean(luma, world)
    ground_luma = mean(luma, ground)
    contrast = float(luma[ground].std() / (ground_luma + 1e-3)) if ground.any() else 0.0
    bright = world & (luma > max(0.6, 4.0 * world_luma))
    bright_fraction = float(bright.sum() / max(world.sum(), 1))
    return np.array([sky.mean(), log_luma(sky_luma), mean(saturation, sky), mean(blue, sky),
                     log_luma(world_luma), contrast, bright_fraction,
                     highlight_fraction(luma, saturation, ground, ground_luma)])


def highlight_fraction(luma, saturation, ground, ground_luma):
    if not ground.any():
        return 0.0
    highlights = ground & (luma > HIGHLIGHT_RATIO * ground_luma) & (saturation < HIGHLIGHT_SATURATION)
    return float(highlights.sum() / ground.sum())


def frame_features(frame):
    return features(*sample_cells(frame))
