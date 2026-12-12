def denoise(model, noisy, signal, detail, roughness):
    import numpy as np
    from train_appearance import predict
    return predict(model, np.column_stack((noisy, signal, detail, roughness)))[:, 0]


def training_pairs(seed, count):
    import numpy as np
    rng = np.random.default_rng(seed)
    detail = rng.uniform(-1, 1, count)
    roughness = rng.uniform(0, 1, count)
    clean = roughness * (0.55 * rng.uniform(-1, 1, count) + detail)
    signal = rng.choice([0.08, 0.8, 0.99], count)
    noisy = signal * clean + np.sqrt(1 - signal ** 2) * rng.normal(size=count)
    return np.column_stack((noisy, signal, detail, roughness)), clean[:, None]


if __name__ == "__main__":
    from pathlib import Path
    from train_appearance import fit, export

    model = fit(*training_pairs(41, 48000), 16, 193)
    inputs, target = training_pairs(461, 4096)
    error = abs(denoise(model, *inputs.T) - target[:, 0]).mean()
    print("Held-out denoising MAE", error)
    path = Path(__file__).resolve().parents[1] / "shaders/detail_weights.hlsl"
    path.write_text(export("PredictCleanDetail", model) + "\n", encoding="utf-8")
