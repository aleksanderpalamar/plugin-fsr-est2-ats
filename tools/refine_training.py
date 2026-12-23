from dataclasses import dataclass

import torch

from refine_losses import appearance_loss, leak_loss, structure_loss, tone_loss
from refine_model import RefineNet, model_inputs


@dataclass(frozen=True)
class TrainConfig:
    width: int = 16
    scales: int = 2
    geometry: bool = True
    steps: int = 3000
    batch: int = 8
    size: int = 192
    learning_rate: float = 1e-3
    appearance: float = 1.0
    structure: float = 2.0
    tone: float = 1.0
    change: float = 0.2
    leak: float = 0.0
    seed: int = 21


def batch_loss(model, batch, pools, config, seed):
    rgb, material, slope, facing = batch
    output = model(rgb, model_inputs(rgb, material, slope, facing, config.geometry), strength=1.0)
    terms = {"appearance": appearance_loss(output, material, pools, seed),
             "structure": structure_loss(output, rgb), "tone": tone_loss(output, rgb),
             "change": (output - rgb).abs().mean(), "leak": leak_loss(output, rgb, material)}
    total = sum(getattr(config, name) * value for name, value in terms.items())
    return total, {name: value.item() for name, value in terms.items()}


def train(config, frames, pools, device):
    torch.manual_seed(config.seed)
    generator = torch.Generator().manual_seed(config.seed)
    model = RefineNet(config.width, config.scales).to(device)
    pools = {kind: {region: pool.to(device) for region, pool in regions.items()} for kind, regions in pools.items()}
    optimizer = torch.optim.Adam(model.parameters(), lr=config.learning_rate)
    history = []
    for step in range(config.steps):
        parts, kind = frames.crops(config.batch, config.size, generator)
        batch = [item.to(device) for item in parts]
        total, terms = batch_loss(model, batch, pools[kind], config, seed=step)
        optimizer.zero_grad()
        total.backward()
        optimizer.step()
        history.append(terms)
    return model, history
