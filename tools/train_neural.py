from pathlib import Path

import numpy as np


def examples(seed, count):
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[-2:3, -2:3]
    angle = rng.uniform(0, np.pi, (count, 1, 1))
    distance = x * np.cos(angle) + y * np.sin(angle) + rng.uniform(-1.5, 1.5, angle.shape)
    width = rng.uniform(0.1, 1.8, angle.shape)
    shapes = np.where(rng.random(angle.shape) < 0.5, distance, width - abs(distance))
    clean = np.clip(shapes * rng.uniform(0.5, 3, angle.shape) + 0.5, 0, 1)
    clean *= rng.uniform(0.05, 1, angle.shape)
    core = clean[:, 1:-1, 1:-1]
    mean = (clean[:, 2:, 1:-1] + clean[:, :-2, 1:-1]
            + clean[:, 1:-1, 2:] + clean[:, 1:-1, :-2]) * 0.25
    blurred = core + rng.uniform(0.05, 0.45, angle.shape) * (mean - core)
    center = blurred[:, 1, 1]
    neighbors = blurred[:, [0, 2, 1, 1], [1, 1, 0, 2]]
    delta = center[:, None] - neighbors
    detail = delta.mean(axis=1)
    activity = abs(delta).mean(axis=1)
    gradient = abs(delta[:, 0] - delta[:, 1]) + abs(delta[:, 2] - delta[:, 3])
    inputs = np.column_stack((abs(detail), activity, gradient, np.ones(count)))
    target = np.clip((core[:, 1, 1] - center) * np.sign(detail), 0, 0.04)
    return inputs, target


def fit(inputs, target):
    rng = np.random.default_rng(42)
    weights = rng.normal(0, 0.5, (4, 8))
    weights[3] = rng.uniform(0.01, 0.08, 8)
    output = rng.normal(0, 0.05, 8)
    momentum = np.zeros(40)
    variance = np.zeros(40)
    for step in range(1, 4001):
        batch = rng.integers(len(target), size=512)
        data = inputs[batch]
        hidden = np.maximum(data @ weights, 0)
        error = hidden @ output - target[batch]
        back = error[:, None] * output * (hidden > 0)
        gradient = np.concatenate(((data.T @ back).ravel(), hidden.T @ error)) / len(batch)
        momentum = 0.9 * momentum + 0.1 * gradient
        variance = 0.999 * variance + 0.001 * gradient ** 2
        update = 0.003 * momentum / (np.sqrt(variance) + 1e-8)
        weights -= update[:32].reshape(4, 8)
        output -= update[32:]
    return weights, output


def export(weights, output):
    lines = ["float PredictResidual(float detail, float activity, float gradient) {",
             "    float magnitude = abs(detail);",
             "    float prediction = 0.0f;"]
    for (a, b, c, bias), gain in zip(weights.T, output):
        lines.extend([f"    prediction += {gain:.9f}f * max(0.0f, {a:.9f}f * magnitude",
                      f"        + {b:.9f}f * activity + {c:.9f}f * gradient + {bias:.9f}f);"])
    lines.extend(["    float correction = min(min(magnitude, 0.04f), max(0.0f, prediction));",
                  "    return detail < 0.0f ? -correction : correction;", "}"])
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    model, head = fit(*examples(10, 50000))
    features, labels = examples(11, 10000)
    result = np.maximum(features @ model, 0) @ head
    result = np.clip(result, 0, np.minimum(features[:, 0], 0.04))
    print("Held-out residual MAE", abs(labels - result).mean(), "zero baseline", labels.mean())
    path = Path(__file__).resolve().parents[1] / "shaders/neural_model.hlsl"
    path.write_text(export(model, head), encoding="utf-8")
