"""Generate original tileable maps for the Tenant's damp canvas coat."""

from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter


EXPORT = Path(__file__).resolve().parents[1] / "Tenant" / "WetCoat"
SIZE = 1024
RANDOM = np.random.default_rng(945)


def noise(sigma):
    field = gaussian_filter(RANDOM.standard_normal((SIZE, SIZE)).astype(np.float32), sigma, mode="wrap")
    return field / field.std()


def write(name, values):
    quantized = np.clip(np.round(values * 255), 0, 255).astype(np.uint8)
    Image.fromarray(quantized).save(EXPORT / f"T_TenantCoat_{name}.png")


def main():
    EXPORT.mkdir(parents=True, exist_ok=True)
    v, u = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32) / SIZE
    runoff = noise((48, 10)) * 0.54 + noise((150, 21)) * 0.32 + noise((10, 4)) * 0.14
    wet = np.clip((runoff - 0.04) / 1.65, 0, 1)
    grain = noise(0.7)
    warps = np.cos(2 * np.pi * 163 * u)
    wefts = np.cos(2 * np.pi * 174 * v)
    weave = 0.55 * warps + 0.30 * wefts + 0.15 * warps * wefts
    brightness = 0.88 - wet * 0.23 + noise((9, 6)) * 0.06 + weave * 0.035
    albedo = brightness[..., None] * np.array([0.153, 0.201, 0.204], dtype=np.float32)
    write("D", albedo)
    height = 0.020 * weave + 0.014 * grain + 0.015 * noise((3, 5))
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * 0.5
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 0.5
    tangent = np.stack((-dx * 4.0, dy * 4.0, np.ones_like(height)), axis=-1)
    tangent /= np.linalg.norm(tangent, axis=-1, keepdims=True)
    write("N", tangent * 0.5 + 0.5)
    write("R", np.clip(0.62 - wet * 0.39 + grain * 0.019, 0.22, 0.69))


main()
