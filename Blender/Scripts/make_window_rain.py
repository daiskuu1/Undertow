"""Make a tileable mask for rain running down the apartment windows."""

from pathlib import Path

import numpy as np
from PIL import Image


SIZE = 1024
RANDOM = np.random.default_rng(35890)
OUTPUT = Path(__file__).resolve().parents[1] / "Building" / "Textures" / "T_WindowRain.png"


def main():
    rain = np.zeros((SIZE, SIZE), dtype=np.float32)
    for _ in range(310):
        x, y = RANDOM.integers(0, SIZE, 2)
        length = int(RANDOM.uniform(6, 72) ** 1.15)
        width = RANDOM.uniform(0.42, 1.4)
        strength = RANDOM.uniform(0.14, 0.75)
        d = np.arange(-3, length + 4)
        tail = np.exp(-np.maximum(d, 0) / (length * 0.39))
        tail *= np.exp(-np.maximum(-d, 0) ** 2 / 3.8)
        tail *= 0.48 + 0.52 * np.sin(0.4 * d + RANDOM.uniform(0, 6.28)) ** 2
        bend = np.rint(1.7 * np.sin(d * 0.045 + RANDOM.uniform(0, 6.28))).astype(np.int32)
        for offset in range(-4, 5):
            deposit = strength * tail * np.exp(-0.5 * (offset / width) ** 2)
            rows, cols = (y - d) % SIZE, (x + bend + offset) % SIZE
            rain[rows, cols] = np.maximum(rain[rows, cols], deposit)

    for _ in range(450):
        x, y = RANDOM.integers(0, SIZE, 2)
        strength = RANDOM.uniform(0.06, 0.35)
        for dx, dy, weight in ((0, 0, 1), (-1, 0, .35), (1, 0, .3), (0, 1, .52), (0, -1, .43)):
            row, col = (y + dy) % SIZE, (x + dx) % SIZE
            rain[row, col] = max(rain[row, col], strength * weight)

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(np.round(rain * 255).astype(np.uint8)).save(OUTPUT)


if __name__ == "__main__":
    main()
