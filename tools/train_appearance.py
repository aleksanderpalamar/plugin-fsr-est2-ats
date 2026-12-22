from pathlib import Path

import numpy as np


def fit(x, y, width, seed):
    rng = np.random.default_rng(seed)
    params = [rng.normal(0, 0.4, (x.shape[1], width)), np.full(width, 0.1),
              rng.normal(0, 0.2, (width, y.shape[1])), np.zeros(y.shape[1])]
    first = [np.zeros_like(p) for p in params]
    second = [np.zeros_like(p) for p in params]
    for step in range(1, 3001):
        idx = rng.integers(len(x), size=256)
        a, b, c, d = params
        h = np.maximum(x[idx] @ a + b, 0)
        error = (h @ c + d - y[idx]) / len(idx)
        back = (error @ c.T) * (h > 0)
        gradients = [x[idx].T @ back, back.sum(0), h.T @ error, error.sum(0)]
        for i, grad in enumerate(gradients):
            first[i] = 0.9 * first[i] + 0.1 * grad
            second[i] = 0.999 * second[i] + 0.001 * grad ** 2
            rate = 0.004 * np.sqrt(1 - 0.999 ** step) / (1 - 0.9 ** step)
            params[i] -= rate * first[i] / (np.sqrt(second[i]) + 1e-8)
    return params


def predict(model, x):
    a, b, c, d = model
    return np.maximum(x @ a + b, 0) @ c + d


ROUGHNESS = np.array([.9, .8, .25, .15, 1.0])
REFLECTANCE = np.array([.04, .04, .05, .5, 0.0])


def shadow(luma):
    t = np.clip((luma - .02) / .23, 0, 1)
    return 1 - t * t * (3 - 2 * t)


def fresnel(labels, facing):
    base = REFLECTANCE[labels]
    return base + (1 - base) * (1 - facing) ** 5 * (labels < 4)


def samples(seed, count):
    rng = np.random.default_rng(seed)
    labels = rng.integers(5, size=count)
    palette = np.array([[.14, .14, .14], [.10, .32, .05], [.68, .07, .04],
                        [.53, .55, .58], [.41, .51, .83]])
    color = palette[labels] * rng.uniform(.45, 1.3, (count, 1))
    paint = labels == 2
    color[paint] = rng.permuted(color[paint], axis=1)
    rgb = np.clip(color + rng.normal(0, .025, color.shape), 0, 1)
    activity = np.array([.23, .52, .11, .26, .035])[labels]
    activity = np.clip(activity * rng.uniform(.25, 1.75, count), 0, 1)
    luma = rgb @ [.2126, .7152, .0722]
    detail = rng.uniform(-1, 1, count) * activity
    slope = rng.uniform(-1, 1, count)
    facing = rng.uniform(0, 1, count)
    diffuse = np.array([.22, .46, .16, .08, 0])[labels] * shadow(luma) * (.5 + .5 * np.maximum(slope, 0))
    specular = fresnel(labels, facing) * (1 - ROUGHNESS[labels]) * (.3 + .7 * luma)
    texture = np.array([.55, .68, .16, .24, 0])[labels] * detail
    changes = rng.uniform(0, 1, (count, 2))
    history = .8 * np.exp(-5 * (changes ** 2).sum(axis=1, keepdims=True))
    return (np.column_stack((rgb, activity)), np.eye(5)[labels],
            np.column_stack((luma, detail, slope, facing)),
            np.column_stack((diffuse, specular, texture)), changes, history)


def condition(model, x, context):
    materials = np.clip(predict(model, x), 0, 1)
    return np.column_stack((materials[:, :4], context))


def train(frames=None):
    x, labels, context, targets, changes, history = samples(61, 48000)
    if frames is not None:
        x, labels, context, targets = frames
    classifier = fit(x, labels, 16, 11)
    decoder = fit(condition(classifier, x, context), targets, 24, 12)
    gate = fit(changes, history, 8, 13)
    return classifier, decoder, gate


def evaluate(models, seed, frames=None):
    classifier, decoder, gate = models
    x, labels, context, targets, changes, history = samples(seed, 10000)
    if frames is not None:
        x, labels, context, targets = frames
    data = condition(classifier, x, context)
    output = predict(decoder, data)
    ratio = abs(output - targets).mean(0) / np.maximum(abs(targets).mean(0), 1e-8)
    scores = data[:, :4]
    classes = np.where(scores.max(1) >= .45, scores.argmax(1), 4)
    truth = labels.argmax(1)
    glossy = (truth == 2) | (truth == 3)
    grazing = output[glossy & (context[:, 3] < .2), 1].mean()
    facing = max(output[glossy & (context[:, 3] > .8), 1].mean(), 1e-6)
    ground = (truth <= 1)
    return dict(classification=float((classes == truth).mean()),
                lighting_error_ratio=float(max(ratio[:2])), detail_error_ratio=float(ratio[2]),
                history_error=float(abs(predict(gate, changes) - history).mean()),
                fresnel_gain=float(grazing / facing),
                lit_fill=float(abs(output[context[:, 0] > .5, 0]).mean()),
                shadow_fill=float(output[ground & (context[:, 0] < .03), 0].mean()),
                texture_mean=float(output[:, 2].mean()))


def vector(values):
    return f"float{len(values)}(" + ", ".join(f"{v:.9g}f" if "." in f"{v:.9g}" or "e" in f"{v:.9g}"
                                            else f"{v:.1f}f" for v in values) + ")"


def export(name, model):
    a, b, c, d = model
    size = min(4, len(a))
    groups = len(a) // size
    args = ", ".join(f"float{size} x{i}" for i in range(groups))
    result = "float" if len(d) == 1 else f"float{len(d)}"
    lines = [f"{result} {name}({args}) {{"]
    for j in range(0, len(b), 4):
        lines.append(f"    float4 h{j} = max(0.0f, {vector(b[j:j+4])}")
        for i, row in enumerate(a):
            lines.append(f"        + x{i//size}.{'xyzw'[i%size]} * {vector(row[j:j+4])}")
        lines[-1] += ");"
    for i, bias in enumerate(d):
        lines.append(f"    float y{i} = {bias:.10f}f")
        for j in range(0, len(b), 4):
            lines.append(f"        + dot(h{j}, {vector(c[j:j+4, i])})")
        lines[-1] += ";"
    values = ", ".join(f"y{i}" for i in range(len(d)))
    lines.extend(["    return " + (values if len(d) == 1 else f"{result}({values})") + ";", "}"])
    return "\n".join(lines)


if __name__ == "__main__":
    from argparse import ArgumentParser
    from appearance_dataset import load_frames

    parser = ArgumentParser()
    parser.add_argument("--dataset", type=Path)
    args = parser.parse_args()
    models = train(load_frames(args.dataset / "train") if args.dataset else None)
    validation = load_frames(args.dataset / "validation") if args.dataset else None
    print(evaluate(models, 907, validation))
    classifier, decoder, gate = models
    a, b, c, d = classifier
    functions = [export("MaterialScores", (a, b, c[:, :4], d[:4])),
                 export("GenerateAppearance", decoder), export("HistoryWeight", gate)]
    path = Path(__file__).resolve().parents[1] / "shaders/appearance_weights.hlsl"
    path.write_text("\n\n".join(functions) + "\n", encoding="utf-8")
