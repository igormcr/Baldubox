#!/usr/bin/env python3
"""Monta folhas de contato (_preview_*.png) com todos os mapas gerados por gen_textures.py,
para revisao rapida no editor/Git. Saida em SourceArt/Textures/.

Uso:  python Tools/Textures/make_previews.py [--thumb 200]
Dependencias:  pip install numpy pillow
"""
from __future__ import annotations

import argparse
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TEX = os.path.join(ROOT, "SourceArt", "Textures")


def sheet(folder: str, out: str, cols: int, thumb: int, suffix: str, title: str) -> None:
    files = sorted(f for f in os.listdir(folder) if f.endswith(suffix + ".png"))
    rows = (len(files) + cols - 1) // cols
    pad, label_h, top = 10, 18, 26
    width = cols * thumb + (cols + 1) * pad
    height = top + rows * (thumb + label_h + pad) + pad
    img = Image.new("RGB", (width, height), (20, 17, 13))
    dr = ImageDraw.Draw(img)
    dr.text((pad, 6), title, fill=(224, 168, 74))
    for i, f in enumerate(files):
        im = Image.open(os.path.join(folder, f)).convert("RGB").resize((thumb, thumb), Image.LANCZOS)
        x = pad + (i % cols) * (thumb + pad)
        y = top + (i // cols) * (thumb + label_h + pad)
        img.paste(im, (x, y))
        dr.text((x + 2, y + thumb + 3), f.replace(".png", ""), fill=(217, 199, 160))
    img.save(out, optimize=True)
    print("wrote", os.path.relpath(out, ROOT), img.size)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--thumb", type=int, default=200)
    args = ap.parse_args()
    s = args.thumb
    city = os.path.join(TEX, "City")
    chars = os.path.join(TEX, "Characters")
    sheet(city, os.path.join(TEX, "_preview_city_albedo.png"), 4, s, "_D", "Baldubox - City textures (albedo _D)")
    sheet(city, os.path.join(TEX, "_preview_city_normal.png"), 4, s, "_N", "Baldubox - City textures (normal _N, DirectX)")
    sheet(city, os.path.join(TEX, "_preview_city_orm.png"), 4, s, "_ORM", "Baldubox - City textures (ORM: R=AO G=Rough B=Metal)")
    sheet(chars, os.path.join(TEX, "_preview_characters_albedo.png"), 4, s * 2, "_D",
          "Baldubox - Character base textures (albedo _D): Skin / Cloth / Leather / Mail")
    sheet(chars, os.path.join(TEX, "_preview_characters_normal.png"), 4, s * 2, "_N",
          "Baldubox - Character base textures (normal _N, DirectX)")
    sheet(chars, os.path.join(TEX, "_preview_characters_orm.png"), 4, s * 2, "_ORM",
          "Baldubox - Character base textures (ORM: R=AO G=Rough B=Metal)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
