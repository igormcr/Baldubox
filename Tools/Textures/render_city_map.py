#!/usr/bin/env python3
"""Renderiza o mapa da cidade (ARENA-02, KCityRows em Grid.cpp) com as texturas PBR geradas por
gen_textures.py: vista top-down texturizada, com luz direcional suave, sombra das pecas altas
e brilho dos braseiros. Saida: SourceArt/Reference/city_map_textured.png.

Uso:  python Tools/Textures/render_city_map.py [--tile-px 32]
Dependencias:  pip install numpy pillow
"""
from __future__ import annotations

import argparse
import os
import re
import sys

import numpy as np
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
GRID_CPP = os.path.join(ROOT, "Source", "RulesCore", "Private", "RulesCore", "Grid.cpp")
TEX_DIR = os.path.join(ROOT, "SourceArt", "Textures", "City")
OUT = os.path.join(ROOT, "SourceArt", "Reference", "city_map_textured.png")

F32 = np.float32


def load_city_rows() -> list[str]:
    src = open(GRID_CPP, encoding="utf-8").read()
    m = re.search(r"KCityRows\[KCityHeight\]\s*=\s*\{(.*?)\};", src, re.S)
    if not m:
        raise SystemExit("KCityRows nao encontrado em Grid.cpp")
    body = re.sub(r"//[^\n]*", "", m.group(1))
    rows = re.findall(r'"([^"]*)"', body)
    mw = re.search(r"KCityWidth\s*=\s*(\d+)", src)
    mh = re.search(r"KCityHeight\s*=\s*(\d+)", src)
    width = int(mw.group(1)) if mw else len(rows[0]) if rows else 0
    height = int(mh.group(1)) if mh else len(rows)
    if len(rows) != height or any(len(r) != width for r in rows):
        raise SystemExit(f"KCityRows invalido (esperado {width}x{height})")
    return rows  # rows[y], y=0 no sul


def city_ring_bounds(rows: list[str]) -> tuple[int, int, int, int]:
    """Retangulo (min_x, max_x, min_y, max_y) do anel da muralha: caixa dos tiles `#`/`P`."""
    xs = [x for y, row in enumerate(rows) for x, ch in enumerate(row) if ch in "#P"]
    ys = [y for y, row in enumerate(rows) for x, ch in enumerate(row) if ch in "#P"]
    return min(xs), max(xs), min(ys), max(ys)


class Mat:
    def __init__(self, name: str, px: int):
        def rd(suffix):
            im = Image.open(os.path.join(TEX_DIR, f"T_{name}_{suffix}.png")).convert("RGB")
            return np.asarray(im.resize((px, px), Image.LANCZOS), dtype=F32) / 255.0
        self.d = rd("D")
        nrm = rd("N") * 2.0 - 1.0
        self.n = nrm / np.maximum(np.linalg.norm(nrm, axis=-1, keepdims=True), 1e-5)
        orm = rd("ORM")
        self.ao = orm[..., 0]
        self.rough = orm[..., 1]
        self.metal = orm[..., 2]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--tile-px", type=int, default=32)
    ap.add_argument("--out", default=OUT)
    args = ap.parse_args()
    T = args.tile_px
    rows = load_city_rows()
    N = len(rows)
    ring_min_x, ring_max_x, ring_min_y, ring_max_y = city_ring_bounds(rows)

    mats = {n: Mat(n, T) for n in ("City_Street", "City_Plaza", "City_Wall", "City_Keep", "City_Roof",
                                   "City_Forest", "City_Wood", "City_Water", "City_Ice", "City_Grease", "City_Fire")}

    # luz direcional suave vinda de cima-esquerda (coordenadas de imagem, y para baixo)
    L = np.array([-0.42, -0.52, 0.74], dtype=F32)
    L /= np.linalg.norm(L)

    def lit(mat_name: str, tint: float = 1.0, emissive: float = 0.0, variant: int = 0) -> np.ndarray:
        m = mats[mat_name]
        d, n, ao = m.d, m.n, m.ao
        # rotacao/flip deterministicos por tile para quebrar a repeticao (a textura e tileavel)
        k = variant % 4
        if k:
            d, n, ao = np.rot90(d, k), np.rot90(n, k), np.rot90(ao, k)
        if variant & 4:
            d, n, ao = d[:, ::-1], n[:, ::-1].copy(), ao[:, ::-1]
            n[..., 0] = -n[..., 0]
        ndl = np.clip((n * L).sum(axis=-1), 0.0, 1.0)
        shade = 0.62 + 0.55 * ndl                      # relight suave
        col = d * tint * (shade * ao)[..., None]
        if emissive > 0.0:
            col = d * (1.0 + emissive * 0.6)
        return np.clip(col, 0.0, 1.0)

    size = N * T
    canvas = np.zeros((size, size, 3), dtype=F32)
    raised = np.zeros((N, N), dtype=bool)              # pecas altas/bloqueadas que projetam sombra

    for y in range(N):
        for x in range(N):
            ch = rows[y][x]
            ring = (x in (ring_min_x, ring_max_x)) or (y in (ring_min_y, ring_max_y))
            var = (x * 7 + y * 13 + (x * y) % 5) % 8
            jitter = 0.95 + (((x * 31 + y * 17) % 11) / 10.0) * 0.1
            if ch == '.':
                tile, tint, em, up = lit("City_Street", jitter, 0.0, var), 0, 0, False
            elif ch == 'w':                            # piso de madeira (interior de casa)
                tile, tint, em, up = lit("City_Wood", 1.05 * jitter, 0.0, var), 0, 0, False
            elif ch == 'd':                            # porta (vao de parede)
                tile, tint, em, up = lit("City_Wood", 0.72, 0.0, var), 0, 0, False
            elif ch == 'b':                            # cama (2 tiles)
                tile, tint, em, up = lit("City_Wood", 1.18 * jitter, 0.0, var), 0, 0, True
            elif ch == 't':                            # mesa (2 tiles)
                tile, tint, em, up = lit("City_Wood", 0.92 * jitter, 0.0, var), 0, 0, True
            elif ch == 'c':                            # cadeira (1 tile)
                tile, tint, em, up = lit("City_Wood", 1.02 * jitter, 0.0, var), 0, 0, True
            elif ch == '1':
                tile, tint, em, up = lit("City_Plaza", 1.04 * jitter, 0.0, var), 0, 0, True
            elif ch == '2':
                tile, tint, em, up = lit("City_Keep", 1.12, 0.0, var), 0, 0, True
            elif ch == 's':
                tile, tint, em, up = lit("City_Wood", 1.08, 0.0, var), 0, 0, False
            elif ch == '~':
                tile, tint, em, up = lit("City_Water", 1.05, 0.0, var), 0, 0, False
            elif ch == 'i':
                tile, tint, em, up = lit("City_Ice", 1.0, 0.0, var), 0, 0, False
            elif ch == 'o':
                tile, tint, em, up = lit("City_Grease", 1.9, 0.0, var), 0, 0, False
            elif ch == '*':
                tile, tint, em, up = lit("City_Fire", 1.0, 1.1, 0), 0, 0, False
            elif ch == '=':
                tile, tint, em, up = lit("City_Keep", 0.88, 0.0, 0), 0, 0, True
            elif ch == 'P':
                tile, tint, em, up = lit("City_Keep", 0.78, 0.0, 0), 0, 0, True
            elif ch == '#':
                if ring:                               # muralha: alvenaria
                    tile, tint, em, up = lit("City_Wall", 0.96, 0.0, (x * 5 + y * 3) % 2), 0, 0, True
                else:                                  # paredes das casas: alvenaria
                    tile, tint, em, up = lit("City_Wall", 1.04 * jitter, 0.0, var), 0, 0, True
            elif ch == 'T':
                tile, tint, em, up = lit("City_Forest", 0.94 + 0.12 * jitter, 0.0, var), 0, 0, True
            else:
                tile, tint, em, up = lit("City_Street", 1.0, 0.0, 0), 0, 0, False

            img_y = N - 1 - y
            canvas[img_y * T:(img_y + 1) * T, x * T:(x + 1) * T] = tile
            raised[y, x] = up

            if up:
                blk = canvas[img_y * T:(img_y + 1) * T, x * T:(x + 1) * T]
                # bisel: topo/esquerda claro, base/direita escuro (destaque de altura)
                blk[:2, :, :] *= 1.22
                blk[:, :2, :] *= 1.16
                blk[-2:, :, :] *= 0.62
                blk[:, -2:, :] *= 0.66
                blk = np.clip(blk, 0.0, 1.0)
                canvas[img_y * T:(img_y + 1) * T, x * T:(x + 1) * T] = blk

    # sombra projetada pelas pecas altas (luz de cima-esquerda -> sombra para baixo-direita)
    mask = np.kron(raised[::-1], np.ones((T, T), dtype=bool))   # raised em coords de imagem
    off = max(2, T // 12)
    shadow = np.zeros_like(mask)
    shadow[off:, off:] = mask[:-off, :-off]
    shadow = shadow & ~mask
    canvas[shadow] *= 0.58

    # brilho aditivo dos braseiros
    glow = np.zeros((size, size), dtype=F32)
    gy, gx = np.mgrid[0:size, 0:size].astype(F32)
    for y in range(N):
        for x in range(N):
            if rows[y][x] != '*':
                continue
            cx = (x + 0.5) * T
            cy = (N - 1 - y + 0.5) * T
            r2 = (gx - cx) ** 2 + (gy - cy) ** 2
            glow += np.exp(-r2 / (2.0 * (T * 1.15) ** 2))
    canvas = canvas + glow[..., None] * np.array([0.55, 0.24, 0.05], dtype=F32)
    canvas = np.clip(canvas, 0.0, 1.0)

    out = (canvas * 255.0 + 0.5).astype(np.uint8)
    Image.fromarray(out, "RGB").save(args.out, optimize=True)
    print(f"wrote {args.out} ({size}x{size})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
