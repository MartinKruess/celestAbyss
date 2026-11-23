"""Bake the repeating frost, fracture and cloudy-ice masks for the ice vines."""

from pathlib import Path
import struct
import sys

import numpy as np


SIZE = 512


def cell_edges(u, v, columns, rows, rng):
    """Approximate Voronoi edge distance on a periodic, jittered lattice."""
    sites = rng.uniform(.08, .92, (rows, columns, 2))
    x = u * columns
    y = v * rows
    ix = np.floor(x).astype(int)
    iy = np.floor(y).astype(int)
    first = np.full_like(x, np.inf)
    second = first.copy()
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            col, row = ix + dx, iy + dy
            offset = sites[row % rows, col % columns]
            distance = (x - col - offset[..., 0]) ** 2 + (y - row - offset[..., 1]) ** 2
            second = np.minimum(second, np.maximum(first, distance))
            first = np.minimum(first, distance)
    return np.sqrt(second) - np.sqrt(first)


def bake(output):
    rng = np.random.default_rng(43587)
    coords = (np.arange(SIZE) + .5) / SIZE
    u, v = np.meshgrid(coords, coords)
    phase = 2 * np.pi
    drift = np.sin(phase * (u + v))
    cloudy = (.50 + .22 * drift + .13 * np.sin(phase * (2 * u - v))
              + .09 * np.sin(phase * (5 * u + 2 * v)) + .06 * np.cos(phase * (9 * u - 5 * v)))
    layers = cell_edges(u + .042 * drift, v - u + .038 * np.sin(phase * (3 * u + v)), 5, 9, rng)
    fractures = cell_edges(u + .013 * drift, v - u + .014 * np.sin(phase * (u + 2 * v)), 16, 13, rng)
    frost = np.exp(-layers * 13) * (.48 + .52 * cloudy)
    cracks = np.clip(.82 * np.exp(-layers * 55) + .68 * np.exp(-fractures * 35), 0, 1)
    pixels = np.rint(np.clip(np.stack((cloudy, cracks, frost), axis=-1), 0, 1) * 255).astype(np.uint8)
    header = struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, SIZE, SIZE, 24, 32)
    output.write_bytes(header + pixels.tobytes())


if __name__ == '__main__':
    bake(Path(sys.argv[1]))
