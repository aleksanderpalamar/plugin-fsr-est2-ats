import torch
import torch.nn.functional as F
from torch import nn

MATERIALS = 6
INPUTS = 3 + MATERIALS + 2
MAX_RESIDUAL = 0.25


def model_inputs(rgb, material, slope, facing, geometry=True):
    labels = F.one_hot((material + 1).long(), MATERIALS).permute(0, 3, 1, 2).to(rgb)
    shape = slope.unsqueeze(1).to(rgb), facing.unsqueeze(1).to(rgb)
    extra = torch.cat([labels, *shape], 1)
    return torch.cat([rgb, extra if geometry else torch.zeros_like(extra)], 1)


def block(inputs, outputs, stride=1):
    return nn.Sequential(nn.Conv2d(inputs, outputs, 3, stride, 1), nn.LeakyReLU(0.1),
                         nn.Conv2d(outputs, outputs, 3, 1, 1), nn.LeakyReLU(0.1))


class RefineNet(nn.Module):
    def __init__(self, width=16, scales=2):
        super().__init__()
        widths = [width * min(2 ** level, 2) for level in range(scales)]
        self.stem = block(INPUTS, widths[0])
        self.down = nn.ModuleList(block(widths[level], widths[level + 1], 2) for level in range(scales - 1))
        self.up = nn.ModuleList(block(widths[level + 1] + widths[level], widths[level]) for level in range(scales - 1))
        self.head = nn.Conv2d(widths[0], 4, 3, 1, 1)
        nn.init.zeros_(self.head.weight)
        nn.init.zeros_(self.head.bias)

    def features(self, inputs):
        levels = [self.stem(inputs)]
        for down in self.down:
            levels.append(down(levels[-1]))
        current = levels.pop()
        for up in reversed(self.up):
            skip = levels.pop()
            current = F.interpolate(current, size=skip.shape[-2:], mode="bilinear", align_corners=False)
            current = up(torch.cat([current, skip], 1))
        return current

    def forward(self, rgb, inputs, strength):
        if strength == 0:
            return rgb
        raw = self.head(self.features(inputs))
        residual = MAX_RESIDUAL * torch.tanh(raw[:, :3])
        confidence = torch.sigmoid(raw[:, 3:4] + 2)
        return (rgb + strength * confidence * residual).clamp(0, 1)
