import numpy as np
import torch

from refine_losses import appearance_loss, halo_ratio, leak_loss, structure_loss, tone_loss
from refine_model import model_inputs

EVAL_SEED = 1000


@torch.no_grad()
def refine(model, frame, config, device, strength=1.0):
    rgb, material, slope, facing = (item.to(device) for item in frame)
    return model(rgb, model_inputs(rgb, material, slope, facing, config.geometry), strength=strength)


@torch.no_grad()
def evaluate(model, frames, pools, device, config):
    pools = {kind: {region: pool.to(device) for region, pool in regions.items()} for kind, regions in pools.items()}
    totals = {"appearance_gap": [], "baseline_gap": [], "structure": [], "tone": [], "change": [], "leak": [], "halo": []}
    finite = True
    for index in range(len(frames)):
        frame = frames.full(index)
        rgb, material = frame[0].to(device), frame[1].to(device)
        output = refine(model, frame, config, device)
        finite = finite and bool(torch.isfinite(output).all())
        reference = pools[frames.kind(index)]
        totals["appearance_gap"].append(float(appearance_loss(output, material, reference, EVAL_SEED)))
        totals["baseline_gap"].append(float(appearance_loss(rgb, material, reference, EVAL_SEED)))
        totals["structure"].append(float(structure_loss(output, rgb)))
        totals["tone"].append(float(tone_loss(output, rgb)))
        totals["change"].append(float((output - rgb).abs().mean()))
        totals["leak"].append(float(leak_loss(output, rgb, material)))
        totals["halo"].append(halo_ratio(output, rgb, material))
    result = {name: float(np.mean(values)) for name, values in totals.items()}
    result["finite"] = finite
    return result
