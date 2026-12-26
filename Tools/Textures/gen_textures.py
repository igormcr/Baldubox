#!/usr/bin/env python3
"""Gera os conjuntos PBR proceduralmente (albedo _D, normal _N, ORM _MSK) para a cidade e para
texturas-base de personagem. Saida: SourceArt/Textures/City e SourceArt/Textures/Characters.

Convencoes (docs/direcao-arte.md §4.1):
  _D   Base Color, sRGB
  _N   Normal, linear, DirectX (verde para baixo)
  _ORM R = AO, G = Roughness, B = Metallic (linear)

Uso:  python Tools/Textures/gen_textures.py [--size 512]
Dependencias:  pip install numpy pillow
"""
from __future__ import annotations

import argparse
import os
import sys
import zlib

import numpy as np
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT_CITY = os.path.join(ROOT, "SourceArt", "Textures", "City")
OUT_CHAR = os.path.join(ROOT, "SourceArt", "Textures", "Characters")

F32 = np.float32


# ----------------------------------------------------------------------------- ruido tileavel
def _smooth(t: np.ndarray) -> np.ndarray:
    return t * t * (3.0 - 2.0 * t)


def value_noise(size: int, cells: int, rng: np.random.Generator) -> np.ndarray:
    """Ruido de valor bilinear periodico em [0, 1)."""
    g = rng.random((cells, cells)).astype(F32)
    c = (np.arange(size, dtype=F32) + 0.5) * cells / size
    i0 = np.floor(c).astype(np.int64)
    f = _smooth((c - i0).astype(F32))
    i0 %= cells
    i1 = (i0 + 1) % cells
    rows = g[i0] * (1.0 - f)[:, None] + g[i1] * f[:, None]
    return rows[:, i0] * (1.0 - f)[None, :] + rows[:, i1] * f[None, :]


def fbm(size: int, base: int, octaves: int, rng: np.random.Generator, gain: float = 0.5) -> np.ndarray:
    total = np.zeros((size, size), dtype=F32)
    amp, norm, cells = 1.0, 0.0, base
    for _ in range(octaves):
        total += amp * value_noise(size, cells, rng)
        norm += amp
        amp *= gain
        cells *= 2
    return total / norm


def aniso_noise(size: int, cells_x: int, cells_y: int, rng: np.random.Generator) -> np.ndarray:
    g = rng.random((cells_y, cells_x)).astype(F32)
    xs = (np.arange(size, dtype=F32) + 0.5) * cells_x / size
    ys = (np.arange(size, dtype=F32) + 0.5) * cells_y / size
    x0 = np.floor(xs).astype(np.int64)
    y0 = np.floor(ys).astype(np.int64)
    fx = _smooth((xs - x0).astype(F32))[None, :]
    fy = _smooth((ys - y0).astype(F32))[:, None]
    x0 %= cells_x
    y0 %= cells_y
    x1 = (x0 + 1) % cells_x
    y1 = (y0 + 1) % cells_y
    top = g[y0][:, x0] * (1 - fx) + g[y0][:, x1] * fx
    bot = g[y1][:, x0] * (1 - fx) + g[y1][:, x1] * fx
    return top * (1 - fy) + bot * fy


def worley(size: int, cells: int, rng: np.random.Generator, jitter: float = 0.85):
    """Worley periodico. Devolve (F1, F2, cell_id) em unidades de tile (0..1)."""
    jx = (rng.random((cells, cells)).astype(F32) - 0.5) * jitter
    jy = (rng.random((cells, cells)).astype(F32) - 0.5) * jitter
    c = (np.arange(size, dtype=F32) + 0.5) / size
    cy = np.floor(c * cells).astype(np.int64)[:, None]
    cx = np.floor(c * cells).astype(np.int64)[None, :]
    py = np.broadcast_to(c[:, None], (size, size))
    px = np.broadcast_to(c[None, :], (size, size))
    f1 = np.full((size, size), 9.0, dtype=F32)
    f2 = np.full((size, size), 9.0, dtype=F32)
    cid = np.zeros((size, size), dtype=np.int32)
    for oy in (-1, 0, 1):
        for ox in (-1, 0, 1):
            ny = (cy + oy) % cells
            nx = (cx + ox) % cells
            dx = (cx + ox + 0.5 + jx[ny, nx]) / cells - px
            dy = (cy + oy + 0.5 + jy[ny, nx]) / cells - py
            d = np.sqrt(dx * dx + dy * dy).astype(F32)
            closer = d < f1
            f2 = np.where(closer, f1, np.minimum(f2, d))
            cid = np.where(closer, (ny * cells + nx).astype(np.int32), cid)
            f1 = np.where(closer, d, f1)
    return f1, f2, cid


def lerp(a, b, t):
    a = np.asarray(a, dtype=F32)
    b = np.asarray(b, dtype=F32)
    t = np.asarray(t, dtype=F32)
    if t.ndim == 2 and (a.ndim == 1 or b.ndim == 1):
        t = t[..., None]
    return a * (1.0 - t) + b * t


def color(hex_str: str) -> np.ndarray:
    h = hex_str.lstrip("#")
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], dtype=F32)


def mix_color(c0, c1, t):
    """c0/c1: (3,) ou (H,W,3); t: (H,W)."""
    t = t[..., None] if t.ndim == 2 else t
    return lerp(c0, c1, t)


# ----------------------------------------------------------------------------- escrita dos mapas
def normal_from_height(height: np.ndarray, strength: float) -> np.ndarray:
    # gradiente em coordenadas de imagem (y para baixo): DirectX = (-dH/dx, -dH/dy, 1)
    dx = (np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)) * 0.5
    dy = (np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)) * 0.5
    n = np.stack([-dx * strength, -dy * strength, np.ones_like(height)], axis=-1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


def to_srgb_for_display(c: np.ndarray) -> np.ndarray:
    """As cores das funcoes de material ja sao sRGB-like em 0..1; apenas satura."""
    return np.clip(c, 0.0, 1.0)


def save_set(out_dir: str, name: str, albedo: np.ndarray, height: np.ndarray, rough, metal, ao,
             normal_strength: float, size: int) -> None:
    os.makedirs(out_dir, exist_ok=True)
    def as3(value):
        if np.isscalar(value):
            return np.full((size, size), float(value), dtype=F32)
        return value.astype(F32)
    rough_a = np.clip(as3(rough), 0.02, 1.0)
    metal_a = np.clip(as3(metal), 0.0, 1.0)
    ao_a = np.clip(as3(ao), 0.0, 1.0)

    d = (to_srgb_for_display(albedo) * 255.0 + 0.5).astype(np.uint8)
    nrm = (normal_from_height(height.astype(F32), normal_strength) * 255.0 + 0.5).astype(np.uint8)
    orm = (np.stack([ao_a, rough_a, metal_a], axis=-1) * 255.0 + 0.5).astype(np.uint8)

    Image.fromarray(d, "RGB").save(os.path.join(out_dir, f"T_{name}_D.png"), optimize=True)
    Image.fromarray(nrm, "RGB").save(os.path.join(out_dir, f"T_{name}_N.png"), optimize=True)
    Image.fromarray(orm, "RGB").save(os.path.join(out_dir, f"T_{name}_ORM.png"), optimize=True)


# ----------------------------------------------------------------------------- materiais da cidade
def mat_cobble(s, rng):
    """Rua de pedra (paralelepipedos irregulares, junta escura, umidade)."""
    f1, f2, cid = worley(s, 9, rng, 0.8)
    edge = np.clip((f2 - f1) * 9.0 * 2.2, 0.0, 1.0)          # 0 na junta, 1 no topo da pedra
    tone = (rng.random(81).astype(F32))[cid]
    stone_d = lerp(color("#5E594E"), color("#8A8373"), tone)
    dirt = fbm(s, 4, 4, rng)
    damp = np.clip((fbm(s, 3, 3, rng) - 0.45) * 3.0, 0.0, 1.0)
    albedo = mix_color(stone_d * 0.92, stone_d * 0.68, damp * 0.6)
    albedo = lerp(color("#25221D"), albedo, edge)
    moss = np.clip((fbm(s, 6, 3, rng) - 0.56) * 5.0, 0.0, 1.0) * (1.0 - edge)
    albedo = mix_color(albedo, color("#4F5D3A"), moss * 0.7)
    height = edge * 0.75 + fbm(s, 32, 2, rng) * 0.18 + dirt * 0.1
    rough = lerp(0.94, 0.78, edge) + damp * 0.1 - moss * 0.1
    ao = lerp(0.45, 1.0, edge)
    return albedo, height, rough, 0.0, ao, 26.0


def mat_flagstone(s, rng):
    """Praca: lajes grandes de calcario claro com musgo nas juntas."""
    f1, f2, cid = worley(s, 4, rng, 0.22)
    edge = np.clip((f2 - f1) * 4.0 * 6.0, 0.0, 1.0)
    tone = (rng.random(16).astype(F32))[cid]
    slab = lerp(color("#8C8574"), color("#A39B88"), tone)
    speck = fbm(s, 24, 3, rng)
    albedo = slab * (0.9 + speck * 0.2)[..., None]
    albedo = lerp(color("#3A352C"), albedo, lerp(0.55, 1.0, edge))
    moss = np.clip((fbm(s, 5, 3, rng) - 0.5) * 6.0, 0.0, 1.0) * (1.0 - edge) * 0.85
    albedo = mix_color(albedo, color("#55653D"), moss)
    crack = np.abs(fbm(s, 7, 3, rng) - 0.5)
    crack = np.clip(1.0 - crack * 26.0, 0.0, 1.0) * 0.5
    albedo *= (1.0 - crack[..., None] * 0.5)
    height = edge * 0.6 + speck * 0.15 - crack * 0.25
    rough = 0.82 + speck * 0.1
    ao = lerp(0.5, 1.0, edge)
    return albedo, height, rough, 0.0, ao, 22.0


def _bond(s, rows, cols, rng, jitter=0.06):
    """Alvenaria em fiada alternada. Devolve (bloco_id, mascara_top, linha, coluna)."""
    ys = (np.arange(s, dtype=F32) + 0.5) / s
    xs = (np.arange(s, dtype=F32) + 0.5) / s
    row_f = ys * rows
    row = np.floor(row_f).astype(np.int64)
    fy = (row_f - row)[:, None] * np.ones((1, s), dtype=F32)
    off = 0.5 * (row % 2)
    col_f = xs[None, :] * cols + off[:, None]
    col = np.floor(col_f).astype(np.int64) % cols
    fx = (col_f - np.floor(col_f)).astype(F32)
    row_m = row[:, None] % rows
    # junta com largura fixa em pixels equivalentes
    jx = 0.045 * cols / 4.0 + jitter * 0.15
    jy = 0.07 * rows / 4.0 + jitter * 0.15
    ex = np.clip((np.minimum(fx, 1.0 - fx) - jx * 0.5) / (jx * 0.5), 0.0, 1.0)
    ey = np.clip((np.minimum(fy, 1.0 - fy) - jy * 0.5) / (jy * 0.5), 0.0, 1.0)
    mask = np.minimum(ex, ey)
    block_id = row_m * cols + col
    return block_id, mask, row_m, col


def mat_wall(s, rng):
    """Muralha: blocos de pedra media cinza-oliva, gastos, com musgo nas juntas."""
    bid, mask, _, _ = _bond(s, 4, 2, rng)
    cells = 4 * 2
    tone = rng.random(cells).astype(F32)[bid]
    stone = lerp(color("#4E4A41"), color("#6B6558"), tone)
    grain = fbm(s, 20, 3, rng)
    albedo = stone * (0.86 + grain * 0.28)[..., None]
    albedo = lerp(color("#1F1D18"), albedo, lerp(0.35, 1.0, mask))
    weather = np.clip((fbm(s, 3, 4, rng) - 0.5) * 3.0, 0.0, 1.0)
    albedo *= (1.0 - weather[..., None] * 0.25)
    moss = np.clip((fbm(s, 5, 3, rng) - 0.52) * 6.0, 0.0, 1.0) * (1.0 - mask)
    albedo = mix_color(albedo, color("#4F5D3A"), moss * 0.8)
    height = mask * 0.8 + grain * 0.15 + tone * 0.05
    rough = 0.88 - weather * 0.08 + moss * 0.05
    ao = lerp(0.42, 1.0, mask)
    return albedo, height, rough, 0.0, ao, 30.0


def mat_keep(s, rng):
    """Torre de menagem: silhares grandes de calcario claro."""
    bid, mask, _, _ = _bond(s, 3, 2, rng, jitter=0.02)
    tone = rng.random(6).astype(F32)[bid]
    stone = lerp(color("#8C8574"), color("#ADA592"), tone)
    grain = fbm(s, 18, 3, rng)
    albedo = stone * (0.88 + grain * 0.2)[..., None]
    albedo = lerp(color("#37332B"), albedo, lerp(0.4, 1.0, mask))
    streak = fbm(s, 5, 3, rng)
    albedo *= (0.86 + streak[..., None] * 0.2)
    height = mask * 0.75 + grain * 0.15
    rough = 0.8 + grain * 0.12
    ao = lerp(0.48, 1.0, mask)
    return albedo, height, rough, 0.0, ao, 26.0


def mat_roof(s, rng):
    """Telhado de ardósia: fileiras de telhas sobrepostas com tons variados e musgo."""
    rows, cols = 8, 8
    ys = (np.arange(s, dtype=F32) + 0.5) / s
    xs = (np.arange(s, dtype=F32) + 0.5) / s
    row_f = ys * rows
    row = np.floor(row_f).astype(np.int64)
    fy = (row_f - row)[:, None] * np.ones((1, s), dtype=F32)
    col_f = xs[None, :] * cols + 0.5 * (row[:, None] % 2)
    fx = (col_f - np.floor(col_f)).astype(F32)
    cid = (row[:, None] % rows) * cols + (np.floor(col_f).astype(np.int64) % cols)
    tone = rng.random(rows * cols).astype(F32)[cid]
    slate = lerp(color("#2F3238"), color("#4B4F58"), tone)
    grain = fbm(s, 26, 2, rng)
    albedo = slate * (0.82 + grain * 0.3)[..., None]
    # sombra da fileira de cima (fy perto de 0 = topo da telha) e recorte arredondado
    seam_x = np.clip((0.5 - np.abs(fx - 0.5)) * cols * 7.0, 0.0, 1.0)
    seam_y = np.clip(fy * 9.0, 0.0, 1.0)
    lip = np.clip((1.0 - fy) * 12.0, 0.0, 1.0) * 0.45   # escurece a base sobreposta
    albedo *= (0.55 + 0.45 * np.minimum(seam_x, seam_y))[..., None]
    albedo *= (1.0 - lip[..., None] * 0.6)
    moss = np.clip((fbm(s, 4, 3, rng) - 0.55) * 5.0, 0.0, 1.0)
    albedo = mix_color(albedo, color("#55613D"), moss * 0.75)
    height = fy * 0.55 + np.minimum(seam_x, 1.0) * 0.25 + grain * 0.08
    rough = 0.7 + grain * 0.12 + moss * 0.15
    ao = np.clip(0.55 + fy * 0.45, 0.0, 1.0) * np.minimum(seam_x, 1.0)
    return albedo, height, rough, 0.0, np.clip(ao, 0.35, 1.0), 24.0


def mat_forest(s, rng):
    """Copa de floresta vista de cima: aglomerados de folhagem em camadas."""
    f1a, f2a, cida = worley(s, 6, rng, 0.95)
    f1b, _, cidb = worley(s, 14, rng, 0.95)
    f1c, _, cidc = worley(s, 28, rng, 0.9)
    big = 1.0 - np.clip(f1a * 6.5, 0.0, 1.0)            # 1 no centro da copa
    mid = 1.0 - np.clip(f1b * 9.0, 0.0, 1.0)
    fine = 1.0 - np.clip(f1c * 12.0, 0.0, 1.0)
    height = big * 0.55 + mid * 0.3 + fine * 0.15 + fbm(s, 40, 2, rng) * 0.06
    tone = (rng.random(36).astype(F32))[cida]
    dark = color("#2C3A20")
    mid_g = color("#4F5D3A")
    light = color("#7C8B4E")
    t = np.clip((height - 0.25) * 1.55, 0.0, 1.0)
    albedo = mix_color(mix_color(dark, mid_g, t), light, np.clip((t - 0.62) * 2.6, 0.0, 1.0))
    albedo *= (0.82 + tone[..., None] * 0.36)
    albedo = mix_color(albedo, color("#5E4B33"), np.clip((fbm(s, 3, 3, rng) - 0.6) * 4.0, 0.0, 1.0) * 0.35)
    rough = 0.92 - fine * 0.06
    ao = np.clip(0.32 + height * 0.85, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 34.0


def mat_wood(s, rng):
    """Tabuas de carvalho (degraus / ponte), veio ao longo de X."""
    planks = 5
    xs = (np.arange(s, dtype=F32) + 0.5) / s
    col_f = xs * planks
    col = np.floor(col_f).astype(np.int64) % planks
    fx = (col_f - np.floor(col_f)).astype(F32)[None, :] * np.ones((s, 1), dtype=F32)
    tone = rng.random(planks).astype(F32)[col][None, :] * np.ones((s, 1), dtype=F32)
    grain = aniso_noise(s, 6, 48, rng)
    grain2 = aniso_noise(s, 14, 96, rng)
    base = lerp(color("#6A4E33"), color("#8A6844"), tone)
    albedo = base * (0.78 + grain * 0.3 + grain2 * 0.12)[..., None]
    gap = np.clip(np.minimum(fx, 1.0 - fx) * planks * 14.0, 0.0, 1.0)
    albedo = lerp(color("#1E160E"), albedo, lerp(0.25, 1.0, gap))
    wear = fbm(s, 5, 3, rng)
    albedo = mix_color(albedo, color("#A88A60"), np.clip((wear - 0.6) * 3.5, 0.0, 1.0) * 0.4)
    height = gap * 0.6 + grain * 0.25 + grain2 * 0.1
    rough = 0.72 + grain * 0.12
    ao = lerp(0.45, 1.0, gap)
    return albedo, height, rough, 0.0, ao, 22.0


def mat_water(s, rng):
    """Agua profunda com ondulacao e reflexos claros."""
    w1 = fbm(s, 4, 4, rng)
    w2 = fbm(s, 9, 3, rng)
    ripple = np.sin((np.arange(s, dtype=F32)[None, :] / s * 8.0 + w2 * 5.0) * 2.0 * np.pi) * 0.5 + 0.5
    h = w1 * 0.6 + w2 * 0.25 + ripple * 0.15
    deep = color("#1D4F7A")
    mid = color("#2F7FB8")
    foam = color("#9CC8E6")
    albedo = mix_color(deep, mid, np.clip(h * 1.25, 0.0, 1.0))
    crest = np.clip((h - 0.66) * 6.0, 0.0, 1.0)
    albedo = mix_color(albedo, foam, crest * 0.55)
    rough = 0.08 + crest * 0.12
    ao = np.ones((s, s), dtype=F32)
    return albedo, h, rough, 0.0, ao, 18.0


def mat_ice(s, rng):
    """Gelo: placas ciano palidas com trincas e bolhas."""
    f1, f2, cid = worley(s, 5, rng, 0.9)
    crack = np.clip(1.0 - (f2 - f1) * 5.5 * 14.0, 0.0, 1.0)
    bub = fbm(s, 30, 2, rng)
    cloud = fbm(s, 5, 3, rng)
    albedo = mix_color(color("#7FC4E0"), color("#C9EEFA"), np.clip(cloud * 1.2, 0.0, 1.0))
    albedo = mix_color(albedo, color("#F2FCFF"), crack * 0.85)
    albedo *= (0.9 + bub[..., None] * 0.16)
    height = cloud * 0.3 - crack * 0.35 + bub * 0.08
    rough = 0.14 + cloud * 0.12 + crack * 0.2
    ao = np.clip(1.0 - crack * 0.35, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 16.0


def mat_grease(s, rng):
    """Graxa: pocao oleosa oliva quase preta, com redemoinhos e bolhas."""
    sw = fbm(s, 2, 3, rng)
    sw2 = fbm(s, 5, 3, rng)
    swirl = np.clip((sw * 0.7 + sw2 * 0.3 - 0.25) * 1.8, 0.0, 1.0)
    albedo = mix_color(color("#16150D"), color("#322C1B"), swirl)
    sheen = np.clip((fbm(s, 3, 3, rng) - 0.56) * 4.0, 0.0, 1.0)
    albedo = mix_color(albedo, color("#585030"), sheen * 0.55)
    f1, f2, cid = worley(s, 16, rng, 0.95)
    bubble = np.clip(1.0 - f1 * 16.0 * 4.0, 0.0, 1.0) ** 2 * (rng.random(256).astype(F32)[cid] > 0.9)
    height = swirl * 0.25 + fbm(s, 12, 2, rng) * 0.1 + bubble * 0.5
    rough = 0.08 + sheen * 0.14 + bubble * 0.2
    ao = np.clip(0.8 + swirl * 0.2, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 12.0


def mat_fire(s, rng):
    """Brasas: carvao escuro rachado com nucleos quentes laranja/amarelo."""
    c1 = fbm(s, 6, 4, rng)
    c2 = fbm(s, 14, 3, rng)
    heat = np.clip((c1 * 0.65 + c2 * 0.35 - 0.42) * 3.2, 0.0, 1.0)
    f1, f2, _ = worley(s, 9, rng, 0.9)
    crack = np.clip(1.0 - (f2 - f1) * 4.5 * 16.0, 0.0, 1.0)
    ember = np.clip(heat * 0.7 + crack * 0.55, 0.0, 1.0)
    coal = color("#1A1410")
    red = color("#B8330C")
    orange = color("#FF7A2E")
    yellow = color("#FFD166")
    albedo = mix_color(mix_color(coal, red, np.clip(ember * 1.6, 0.0, 1.0)), orange, np.clip((ember - 0.45) * 2.2, 0.0, 1.0))
    albedo = mix_color(albedo, yellow, np.clip((ember - 0.8) * 4.0, 0.0, 1.0))
    height = crack * 0.6 + c2 * 0.3
    rough = 0.9 - ember * 0.25
    ao = np.clip(0.6 + ember * 0.4, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 20.0


# ----------------------------------------------------------------------------- texturas-base de personagem
def mat_skin(s, rng):
    """Pele base neutra (humano), com manchas sutis e poros."""
    warm = fbm(s, 3, 4, rng)
    pores = fbm(s, 64, 2, rng)
    freck = np.clip((fbm(s, 26, 2, rng) - 0.68) * 8.0, 0.0, 1.0)
    base = color("#C4906F")
    albedo = base * (0.94 + warm * 0.12)[..., None]
    albedo = mix_color(albedo, color("#B67A62"), np.clip((warm - 0.5) * 2.2, 0.0, 1.0) * 0.4)
    albedo = mix_color(albedo, color("#D7A886"), np.clip((0.5 - warm) * 2.2, 0.0, 1.0) * 0.35)
    albedo *= (0.95 + pores[..., None] * 0.1)
    albedo = mix_color(albedo, color("#8A5C40"), freck * 0.3)
    height = pores * 0.6 + warm * 0.15
    rough = 0.52 + pores * 0.14
    ao = np.clip(0.92 + warm * 0.08, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 8.0


def mat_cloth(s, rng):
    """Tecido de linho base (tintavel): trama e urdidura visiveis."""
    t = np.arange(s, dtype=F32)[None, :] / s * 96.0
    u = np.arange(s, dtype=F32)[:, None] / s * 96.0
    warp = (np.sin(t * 2.0 * np.pi) * 0.5 + 0.5) * (np.sin(u * 2.0 * np.pi * 0.5) * 0.25 + 0.75)
    weft = (np.sin(u * 2.0 * np.pi) * 0.5 + 0.5) * (np.sin(t * 2.0 * np.pi * 0.5) * 0.25 + 0.75)
    warp = np.maximum(warp, weft)            # (1, s) op (s, 1) -> (s, s)
    thread = aniso_noise(s, 32, 12, rng) * 0.25 + aniso_noise(s, 12, 32, rng) * 0.25
    wear = fbm(s, 4, 4, rng)
    base = color("#C9B892")
    albedo = base * (0.72 + warp * 0.26 + thread * 0.14)[..., None]
    albedo = mix_color(albedo, color("#9C8A66"), np.clip((wear - 0.5) * 2.4, 0.0, 1.0) * 0.45)
    height = warp * 0.6 + thread * 0.3
    rough = 0.9 + thread * 0.08
    ao = np.clip(0.66 + warp * 0.38, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 14.0


def mat_leather(s, rng):
    """Couro curtido gasto (marrom-avermelhado), grao fino e riscos."""
    f1, f2, cid = worley(s, 30, rng, 0.95)
    grain = np.clip((f2 - f1) * 30.0 * 2.4, 0.0, 1.0)
    creases = np.clip(1.0 - fbm(s, 7, 3, rng) * 3.2, 0.0, 1.0)
    scuff = aniso_noise(s, 4, 40, rng)
    wear = fbm(s, 4, 4, rng)
    base = lerp(color("#5A3A27"), color("#7A4E34"), wear)
    albedo = base * (0.8 + grain * 0.2 + scuff * 0.1)[..., None]
    albedo *= (1.0 - creases[..., None] * 0.35)
    albedo = mix_color(albedo, color("#A07652"), np.clip((wear - 0.64) * 4.0, 0.0, 1.0) * 0.55)
    height = grain * 0.35 + wear * 0.4 - creases * 0.15
    rough = 0.58 + grain * 0.1 - wear * 0.14 + scuff * 0.08
    ao = np.clip(0.74 + grain * 0.26, 0.0, 1.0)
    return albedo, height, rough, 0.0, ao, 16.0


def mat_mail(s, rng):
    """Cota de malha: aneis de aco entrelacados (metalico)."""
    rings_x, rings_y = 14, 14
    ys = (np.arange(s, dtype=F32) + 0.5) / s
    xs = (np.arange(s, dtype=F32) + 0.5) / s
    X, Y = np.meshgrid(xs, ys)
    best = np.zeros((s, s), dtype=F32)        # 1 = arame do anel, 0 = buraco
    shade = np.zeros((s, s), dtype=F32)
    for phase in (0, 1):
        # fase 0: aneis "deitados" (esticados em X); fase 1: "em pe" (esticados em Y), deslocados meio passo
        if phase == 0:
            ix = np.round(X * rings_x - 0.5)
            iy = np.round(Y * rings_y - 0.5)
            base_x, base_y, sx, sy = 0.5, 0.5, 1.2, 0.82
        else:
            ix = np.round(X * rings_x - 1.0)
            iy = np.round(Y * rings_y)
            base_x, base_y, sx, sy = 1.0, 0.0, 0.82, 1.2
        for oy in (-1, 0, 1):
            for ox in (-1, 0, 1):
                cx = (ix + ox + base_x) / rings_x
                cy = (iy + oy + base_y) / rings_y
                dx = (X - cx) * rings_x / sx
                dy = (Y - cy) * rings_y / sy
                r = np.sqrt(dx * dx + dy * dy)
                wire = np.clip(1.0 - np.abs(r - 0.44) / 0.13, 0.0, 1.0)
                take = wire > best
                best = np.where(take, wire, best)
                shade = np.where(take, np.clip((dx * -0.55 + dy * -0.75) * 0.8 + 0.58, 0.2, 1.0), shade)
    steel = lerp(color("#4A4F57"), color("#A7AEB8"), shade) * (0.5 + best * 0.7)[..., None]
    albedo = mix_color(color("#0B0C0E"), steel, best)
    height = best * 0.9
    rough = lerp(0.95, 0.38, best) + (shade - 0.5) * 0.08
    metal = np.clip(best * 1.0, 0.0, 1.0)
    ao = lerp(0.35, 1.0, best)
    return albedo, height, rough, metal, ao, 30.0


CITY = [
    ("City_Street", mat_cobble),
    ("City_Plaza", mat_flagstone),
    ("City_Wall", mat_wall),
    ("City_Keep", mat_keep),
    ("City_Roof", mat_roof),
    ("City_Forest", mat_forest),
    ("City_Wood", mat_wood),
    ("City_Water", mat_water),
    ("City_Ice", mat_ice),
    ("City_Grease", mat_grease),
    ("City_Fire", mat_fire),
]
CHARACTERS = [
    ("Char_Skin", mat_skin),
    ("Char_Cloth", mat_cloth),
    ("Char_Leather", mat_leather),
    ("Char_Mail", mat_mail),
]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--size", type=int, default=512)
    parser.add_argument("--only", default="", help="filtra pelo prefixo do nome (ex.: City_ ou Char_)")
    args = parser.parse_args()
    s = args.size
    for out_dir, mats in ((OUT_CITY, CITY), (OUT_CHAR, CHARACTERS)):
        for name, fn in mats:
            if args.only and not name.startswith(args.only):
                continue
            rng = np.random.default_rng(zlib.crc32(name.encode("ascii")))
            albedo, height, rough, metal, ao, nstr = fn(s, rng)
            save_set(out_dir, name, albedo, height, rough, metal, ao, nstr, s)
            print(f"ok  {name}  -> {os.path.relpath(out_dir, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
