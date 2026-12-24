from pathlib import Path

import numpy as np

from weather_augment import overcast, rain, night, jitter
from weather_features import features, sample_cells

CONDITIONS = ("sunny", "overcast", "rain", "night")
HIDDEN = 8


def labeled_frames(dataset: Path, labels: Path):
    frames = []
    for line in labels.read_text().splitlines():
        if not line.strip():
            continue
        stem, condition = line.split()
        if condition not in CONDITIONS:
            continue
        path = next(dataset.rglob(f"{stem}.npz"), None)
        if path is None:
            continue
        with np.load(path) as data:
            frames.append(({key: data[key] for key in ("rgb", "material", "slope")}, CONDITIONS.index(condition)))
    return frames


def augment(frames, seed, copies=1):
    rng = np.random.default_rng(seed)
    rows, labels = [], []
    for frame, label in frames:
        cells = sample_cells(frame)
        variants = [(jitter(cells, rng), label) for _ in range(copies)]
        if label < CONDITIONS.index("rain"):
            variants += [(overcast(cells, rng), 1) for _ in range(copies)]
            variants += [(rain(cells, rng), 2) for _ in range(copies)]
        variants += [(night(cells, rng), 3) for _ in range(copies)]
        for variant, variant_label in variants:
            rows.append(features(*variant))
            labels.append(variant_label)
    return np.array(rows), np.array(labels)


def softmax(logits):
    shifted = np.exp(logits - logits.max(axis=1, keepdims=True))
    return shifted / shifted.sum(axis=1, keepdims=True)


def forward(model, x):
    mu, sd, a, b, c, d = model
    hidden = np.tanh(((x - mu) / sd) @ a + b)
    return hidden, hidden @ c + d


def predict(model, x):
    return softmax(forward(model, x)[1])


def train(x, labels, seed, steps=4000):
    rng = np.random.default_rng(seed)
    mu, sd = x.mean(axis=0), x.std(axis=0) + 1e-3
    weights = [rng.normal(0, 0.5, (x.shape[1], HIDDEN)), np.zeros(HIDDEN),
               rng.normal(0, 0.3, (HIDDEN, len(CONDITIONS))), np.zeros(len(CONDITIONS))]
    counts = np.bincount(labels, minlength=len(CONDITIONS)).astype(float)
    sample_weight = (1.0 / np.maximum(counts, 1.0))[labels]
    sample_weight /= sample_weight.sum()
    target = np.eye(len(CONDITIONS))[labels]
    first = [np.zeros_like(w) for w in weights]
    second = [np.zeros_like(w) for w in weights]
    for step in range(1, steps + 1):
        hidden, logits = forward((mu, sd, *weights), x)
        error = (softmax(logits) - target) * sample_weight[:, None]
        back = (error @ weights[2].T) * (1 - hidden ** 2)
        normalized = (x - mu) / sd
        gradients = [normalized.T @ back + 1e-4 * weights[0], back.sum(0), hidden.T @ error + 1e-4 * weights[2],
                     error.sum(0)]
        for i, gradient in enumerate(gradients):
            first[i] = 0.9 * first[i] + 0.1 * gradient
            second[i] = 0.999 * second[i] + 0.001 * gradient ** 2
            rate = 0.01 * np.sqrt(1 - 0.999 ** step) / (1 - 0.9 ** step)
            weights[i] -= rate * first[i] / (np.sqrt(second[i]) + 1e-8)
    return (mu, sd, *weights)


def evaluate(model, x, labels):
    chosen = predict(model, x).argmax(axis=1)
    return {name: float((chosen[labels == i] == i).mean()) for i, name in enumerate(CONDITIONS) if (labels == i).any()}


def vector(values):
    return "float4(" + ", ".join(f"{v:.8f}f" for v in values) + ")"


def export(model, path: Path):
    mu, sd, a, b, c, d = model
    folded = a / sd[:, None]
    bias = b - (mu / sd) @ a
    lines = ["float4 WeatherLogits(float4 x0, float4 x1) {"]
    for j in range(0, HIDDEN, 4):
        lines.append(f"    float4 h{j // 4} = tanh({vector(bias[j:j + 4])}")
        for i, row in enumerate(folded):
            lines.append(f"        + x{i // 4}.{'xyzw'[i % 4]} * {vector(row[j:j + 4])}")
        lines[-1] += ");"
    outputs = []
    for k in range(len(CONDITIONS)):
        terms = " + ".join(f"dot(h{j // 4}, {vector(c[j:j + 4, k])})" for j in range(0, HIDDEN, 4))
        outputs.append(f"{d[k]:.8f}f + {terms}")
    lines.append("    return float4(" + ",\n        ".join(outputs) + ");")
    lines.append("}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def real_features(frames):
    return np.array([features(*sample_cells(frame)) for frame, _ in frames]), np.array([label for _, label in frames])


if __name__ == "__main__":
    from argparse import ArgumentParser

    parser = ArgumentParser()
    parser.add_argument("--dataset", type=Path, required=True)
    parser.add_argument("--labels", type=Path, required=True)
    arguments = parser.parse_args()
    training = labeled_frames(arguments.dataset / "train", arguments.labels)
    validation = labeled_frames(arguments.dataset / "validation", arguments.labels)
    model = train(*augment(training, seed=11), seed=12)
    print("synthetic validation", evaluate(model, *augment(validation, seed=21, copies=1)))
    print("real validation", evaluate(model, *real_features(validation)))
    print("real training", evaluate(model, *real_features(training)))
    export(model, Path(__file__).resolve().parents[1] / "shaders/weather_weights.hlsl")
