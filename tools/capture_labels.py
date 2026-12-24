import numpy as np

ASPHALT, VEGETATION, PAINT, METAL, NONE = range(5)
UNLABELED = -1
NEAR_METERS = 3.0


def view_positions(view_depth, vertical_fov):
    height, width = view_depth.shape
    tangent = np.tan(np.radians(vertical_fov) / 2)
    columns = (2 * (np.arange(width) + 0.5) / width - 1) * tangent * width / height
    rows = (1 - 2 * (np.arange(height) + 0.5) / height) * tangent
    depth = np.where(np.isfinite(view_depth), view_depth, 0.0)
    return np.stack((columns[None, :] * depth, rows[:, None] * depth, depth), axis=-1)


def surface_normals(view_depth, vertical_fov):
    positions = view_positions(view_depth, vertical_fov)
    normal = np.cross(np.gradient(positions, axis=1), np.gradient(positions, axis=0))
    length = np.linalg.norm(normal, axis=-1, keepdims=True)
    normal = np.where(length > 1e-9, normal / np.maximum(length, 1e-9), 0.0)
    normal = np.where(np.sum(normal * -positions, axis=-1, keepdims=True) < 0, -normal, normal)
    finite = np.isfinite(view_depth)
    valid = finite & np.roll(finite, 1, 0) & np.roll(finite, -1, 0) & np.roll(finite, 1, 1) & np.roll(finite, -1, 1)
    return normal, positions, valid


def surface_slope(view_depth, vertical_fov):
    normal, _, valid = surface_normals(view_depth, vertical_fov)
    return np.where(valid, np.clip(normal[..., 1], -1, 1), 0.0).astype(np.float32)


def surface_facing(view_depth, vertical_fov):
    normal, positions, valid = surface_normals(view_depth, vertical_fov)
    distance = np.maximum(np.linalg.norm(positions, axis=-1), 1e-9)
    cosine = np.sum(normal * -positions, axis=-1) / distance
    return np.where(valid, np.clip(cosine, 0, 1), 0.0).astype(np.float32)


def material_labels(display, view_depth, slope):
    red, green, blue = display[..., 0], display[..., 1], display[..., 2]
    brightest = display.max(axis=-1)
    saturation = (brightest - display.min(axis=-1)) / np.maximum(brightest, 1e-6)
    luma = display @ np.array([0.2126, 0.7152, 0.0722])
    labels = np.full(view_depth.shape, UNLABELED, np.int32)
    green_leaf = (green > red * 1.08) & (green > blue * 1.08) & (saturation > 0.12)
    road = (slope > 0.85) & (saturation < 0.22) & (luma > 0.03) & (luma < 0.75)
    labels[road] = ASPHALT
    labels[green_leaf] = VEGETATION
    labels[view_depth < NEAR_METERS] = UNLABELED
    labels[~np.isfinite(view_depth)] = NONE
    return labels
