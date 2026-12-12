import numpy as np


def frame_samples(frame, limit=4096, seed=37):
    rgb, material, slope, targets = (frame[k] for k in ("rgb", "material", "slope", "targets"))
    if material.ndim != 2 or material.shape != slope.shape or not material.size:
        raise ValueError("Expected material and slope maps of equal size")
    if rgb.shape != (*material.shape, 3) or targets.shape != rgb.shape:
        raise ValueError("Expected aligned RGB and target images")
    if material.dtype.kind != "i" or material.min() < -1 or material.max() > 4:
        raise ValueError("Expected signed integer labels from -1 to 4")
    for array in (rgb, slope, targets):
        if array.dtype.kind != "f" or not np.isfinite(array).all():
            raise ValueError("Expected finite floating-point images")
    if rgb.min() < 0 or rgb.max() > 1 or np.abs(slope).max() > 1:
        raise ValueError("Invalid linear color or normal")
    if targets[:, :, :2].min() < 0 or np.abs(targets).max() > 1:
        raise ValueError("Expected unit lighting and signed detail")
    selected = np.flatnonzero(material >= 0)
    if not selected.size:
        raise ValueError("No labeled pixels")
    if len(selected) > limit:
        selected = np.random.default_rng(seed).choice(selected, limit, replace=False)
    y, x = np.unravel_index(selected, material.shape)
    luma = rgb @ np.array([.2126, .7152, .0722], dtype=np.float32)
    padded = np.pad(luma, 1, mode="edge")
    center = luma[y, x]
    differences = np.stack([center - padded[y + dy, x + dx]
                            for dy, dx in [(1, 2), (1, 0), (2, 1), (0, 1)]])
    activity = np.minimum(abs(differences).sum(0), 1)
    detail = np.clip(differences.sum(0), -1, 1)
    location = x.astype(np.float32) * np.float32(.06711056) + y.astype(np.float32) * np.float32(.00583715)
    noise = (np.float32(52.9829189) * (location % 1)) % 1
    mask = np.clip((activity - .01) / .14, 0, 1)
    latent = (noise * 2 - 1) * mask * mask * (3 - 2 * mask)
    return (np.column_stack((rgb[y, x], activity)), np.eye(5)[material[y, x]],
            np.column_stack((center, detail, slope[y, x], latent)), targets[y, x])


def load_frames(directory):
    batches = []
    for i, path in enumerate(sorted(directory.glob("*.npz"))):
        with np.load(path, allow_pickle=False) as frame:
            batches.append(frame_samples(frame, seed=i))
    if not batches:
        raise ValueError("No NPZ frames found")
    return tuple(np.concatenate(group) for group in zip(*batches))
