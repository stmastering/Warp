from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np
from PIL import Image


@dataclass(frozen=True)
class WarpOperation:
    mode: str
    center: tuple[float, float]
    displacement: tuple[float, float] = (0.0, 0.0)
    radius: float = 120.0
    strength: float = 0.0
    region: str = "Manual"
    feather: float = 0.72


def _influence(distance: np.ndarray, radius: float, feather: float) -> np.ndarray:
    if radius <= 0:
        return np.zeros_like(distance, dtype=np.float32)
    t = np.clip(distance / radius, 0.0, 1.0)
    inner = 1.0 - np.clip(feather, 0.0, 1.0)
    u = np.clip((t - inner) / max(feather, 1e-6), 0.0, 1.0)
    smooth = u * u * (3.0 - 2.0 * u)
    return np.where(distance < radius, np.where(t <= inner, 1.0, 1.0 - smooth), 0.0).astype(np.float32)


def render_warp(image: Image.Image, operations: list[WarpOperation]) -> Image.Image:
    if not operations:
        return image.copy()
    src = np.asarray(image.convert("RGBA"), dtype=np.uint8)
    h, w = src.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    map_x, map_y = xx.copy(), yy.copy()

    # Each operation inverse-maps the destination through the source coordinate field.
    for op in reversed(operations):
        cx, cy = op.center
        dx, dy = map_x - cx, map_y - cy
        distance = np.hypot(dx, dy)
        influence = _influence(distance, op.radius, op.feather)
        if op.mode == "push":
            map_x -= op.displacement[0] * influence
            map_y -= op.displacement[1] * influence
        elif op.mode == "width":
            scale = 1.0 + float(np.clip(op.strength, -.75, .75)) * influence
            map_x = cx + dx * scale
            map_y = cy + dy * (1.0 + (scale - 1.0) * .16)
        else:
            raise ValueError(f"Unknown warp mode: {op.mode}")

    map_x = np.clip(map_x, 0, w - 1)
    map_y = np.clip(map_y, 0, h - 1)
    x0, y0 = np.floor(map_x).astype(np.int32), np.floor(map_y).astype(np.int32)
    x1, y1 = np.minimum(x0 + 1, w - 1), np.minimum(y0 + 1, h - 1)
    fx, fy = (map_x - x0)[..., None], (map_y - y0)[..., None]
    a, b = src[y0, x0].astype(np.float32), src[y0, x1].astype(np.float32)
    c, d = src[y1, x0].astype(np.float32), src[y1, x1].astype(np.float32)
    top, bottom = a * (1 - fx) + b * fx, c * (1 - fx) + d * fx
    out = np.clip(top * (1 - fy) + bottom * fy, 0, 255).astype(np.uint8)
    return Image.fromarray(out, "RGBA").convert(image.mode)
