#!/usr/bin/env python3
"""Builds assets/textures from our own photos of the pool de aulas, plus generated ones.

Usage: python3 tools/make_textures.py <photo folder>     (needs Pillow and numpy)
       python3 tools/make_textures.py --derived          only glass and normal maps, without photos
Crop boxes are given on a 1100 x 734 preview of each photo.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter, ImageOps

OUT = Path(__file__).resolve().parent.parent / "assets" / "textures"

CROPS = {  # name: (photo, box, output size)
    "brick": ("3025", (230, 205, 730, 505), (1024, 616)),
    "door": ("3023", (600, 176, 1004, 730), (384, 512)),
    "gate": ("3020", (694, 372, 882, 726), (272, 512)),
    "window": ("3020", (188, 280, 432, 534), (492, 512)),
    "cream": ("3000", (520, 400, 800, 530), (512, 240)),
    "step": ("3018", (330, 510, 760, 570), (512, 72)),
    "riser": ("3018", (330, 430, 700, 462), (512, 48)),
    "sign_floor": ("2998", (50, 81, 114, 240), (160, 400)),
    "sign_exit": ("3020", (893, 371, 933, 427), (128, 180)),
    "sign_safe": ("3031", (63, 96, 115, 184), (128, 216)),
    "sign_pool": ("3023", (431, 158, 499, 211), (192, 150)),
    "sign_extinguisher": ("3031", (246, 309, 280, 376), (128, 256)),
}


def crop(folder, photo, box, size):
    image = ImageOps.exif_transpose(Image.open(folder / f"DSCF{photo}.JPG")).convert("RGB")
    scale = image.width / 1100
    return image.crop([round(v * scale) for v in box]).resize(size, Image.LANCZOS)


def noisy(base, size, spread, seed):
    rng = np.random.default_rng(seed)
    grain = rng.normal(0, spread, (size, size, 1))
    blotch = Image.fromarray(rng.integers(0, 255, (16, 16), np.uint8)).resize((size, size), Image.BICUBIC)
    blotch = (np.asarray(blotch, float)[..., None] - 127) / 127 * spread * 2
    return np.clip(np.array(base, float) + grain + blotch, 0, 255)


def floor():
    """Pale concrete tiles with dark joints; one texture covers 2 x 2 tiles of 1 m."""
    pixels = noisy((172, 166, 154), 512, 4, 1)
    for at in (0, 256):
        pixels[at:at + 4, :] *= 0.6
        pixels[:, at:at + 4] *= 0.6
    return Image.fromarray(pixels.astype(np.uint8))


def rough():
    """Reddish textured panel of the parapets."""
    return Image.fromarray(noisy((170, 105, 88), 256, 12, 2).astype(np.uint8))


def board():
    pixels = noisy((232, 234, 232), 256, 3, 3)
    pixels[:8], pixels[-8:], pixels[:, :8], pixels[:, -8:] = 110, 110, 110, 110
    return Image.fromarray(pixels.astype(np.uint8))


# Textures whose relief is faked with a normal map, and how deep it looks.
RELIEF = {"brick": 3.0, "floor": 1.5, "rough": 2.5, "step": 2.0, "door": 2.0}


def normal_map(name, depth):
    """Takes brightness as height (joints and grooves are darker) and stores its slope as a normal."""
    image = Image.open(OUT / f"{name}.png").convert("L").filter(ImageFilter.GaussianBlur(1.0))
    height = np.asarray(image, float) / 255.0
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * depth
    dy = (np.roll(height, 1, 0) - np.roll(height, -1, 0)) * depth  # rows grow downwards, v upwards
    normal = np.dstack([-dx, -dy, np.ones_like(height)])
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    return Image.fromarray(((normal * 0.5 + 0.5) * 255).round().astype(np.uint8))


def glass():
    """Barred window pane: opaque iron bars over bluish glass that lets through most of the light."""
    pixels = np.zeros((256, 256, 4), np.uint8)
    pixels[:] = (150, 180, 195, 70)
    for x in range(0, 256, 36):
        pixels[:, x : x + 6] = (28, 28, 30, 255)
    pixels[:10], pixels[-10:], pixels[120:127] = (28, 28, 30, 255), (28, 28, 30, 255), (28, 28, 30, 255)
    return Image.fromarray(pixels, "RGBA")


def derived():
    glass().save(OUT / "glass.png", optimize=True)
    for name, depth in RELIEF.items():
        normal_map(name, depth).save(OUT / f"{name}_n.png", optimize=True)


def main():
    if sys.argv[1:] == ["--derived"]:
        derived()
        print("vidrio y mapas de normales en", OUT)
        return
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    OUT.mkdir(parents=True, exist_ok=True)
    for name, (photo, box, size) in CROPS.items():
        crop(folder, photo, box, size).save(OUT / f"{name}.png", optimize=True)
    for name, make in (("floor", floor), ("rough", rough), ("board", board)):
        make().save(OUT / f"{name}.png", optimize=True)
    derived()
    print(f"{len(CROPS) + 3} texturas en {OUT}")


if __name__ == "__main__":
    main()
