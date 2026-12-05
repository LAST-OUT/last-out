"""LAST OUT: original tileable surface textures, generated with plain Python into SourceArt/Textures.

Each surface is two PNGs, 512 px (1024 px for road and ground):
  T_LO_<Name>_D  R = brightness (0.5 is neutral), G = roughness (0.5 is neutral), B = amount of the second colour
  T_LO_<Name>_N  tangent space normal (DirectX, like the engine)
Run by itself:  python lo_textures.py <output folder> [names...]
"""
import math
import os
import random
import struct
import sys
import zlib

S = 512


def clamp(v):
    return 0.0 if v < 0.0 else 1.0 if v > 1.0 else v


def smooth(a, b, v):
    t = clamp((v - a) / (b - a))
    return t * t * (3 - 2 * t)


def noise(cx, cy, seed):
    """Tileable value noise with cx by cy cells."""
    rng = random.Random(seed)
    grid = [[rng.random() for _ in range(cx)] for _ in range(cy)]
    xs = []
    for x in range(S):
        f = x * cx / S
        i = int(f)
        t = f - i
        xs.append((i, (i + 1) % cx, t * t * (3 - 2 * t)))
    out = []
    for y in range(S):
        f = y * cy / S
        j = int(f)
        t = f - j
        t = t * t * (3 - 2 * t)
        a, b = grid[j], grid[(j + 1) % cy]
        row = [p + (q - p) * t for p, q in zip(a, b)]
        out.extend([row[i] + (row[k] - row[i]) * u for i, k, u in xs])
    return out


def fbm(cells, octaves, seed, gain=0.5, stretch=1):
    total, amp, norm = [0.0] * (S * S), 1.0, 0.0
    for o in range(octaves):
        c = min(S, cells * 2 ** o)
        layer = noise(c, max(1, min(S, c * stretch)), seed * 31 + o)
        total = [t + amp * v for t, v in zip(total, layer)]
        norm += amp
        amp *= gain
    return [t / norm for t in total]


def cells(count, seed):
    """Tileable Worley noise: distance to the nearest point and to the second nearest, in cell units."""
    rng = random.Random(seed)
    pts = [[(x + rng.random(), y + rng.random()) for x in range(count)] for y in range(count)]
    near, gap = [], []
    for y in range(S):
        fy = y * count / S
        j = int(fy)
        for x in range(S):
            fx = x * count / S
            i = int(fx)
            d1 = d2 = 9.0
            for dj in (-1, 0, 1):
                row = pts[(j + dj) % count]
                oy = j + dj - (j + dj) % count
                for di in (-1, 0, 1):
                    px, py = row[(i + di) % count]
                    px += i + di - (i + di) % count - fx
                    py += oy - fy
                    d = px * px + py * py
                    if d < d1:
                        d1, d2 = d, d1
                    elif d < d2:
                        d2 = d
            near.append(math.sqrt(d1))
            gap.append(math.sqrt(d2) - math.sqrt(d1))
    return near, gap


def build(name):
    """Returns brightness, roughness, second colour, height (lists) and the normal strength."""
    n = S * S
    xs = [i % S for i in range(n)]
    ys = [i // S for i in range(n)]
    if name == "Concrete":
        big, fine = fbm(4, 4, 1), fbm(64, 3, 2)
        pits = [0.35 * smooth(0.88, 0.96, v) for v in noise(128, 128, 3)]
        seam = [1 - smooth(1, 4, min(x % 256, 256 - x % 256, y % 256, 256 - y % 256)) for x, y in zip(xs, ys)]
        stain = [smooth(0.52, 0.72, v) for v in fbm(3, 4, 5)]
        return ([0.28 + 0.3 * b + 0.16 * f - 0.14 * p - 0.16 * s for b, f, p, s in zip(big, fine, pits, seam)],
                [0.45 + 0.2 * f for f in fine], [0.7 * s for s in stain],
                [0.3 * b + 0.25 * f - 0.5 * p - 0.8 * s for b, f, p, s in zip(big, fine, pits, seam)], 2.2)
    if name == "Asphalt":
        big, grit = fbm(5, 4, 11), fbm(170, 2, 12)
        chips, _ = cells(110, 15)
        _, gap = cells(3, 13)
        warp = fbm(14, 4, 14)
        crack = [(1 - smooth(0.0, 0.009, abs(g - 0.04 + (w - 0.5) * 0.16))) * smooth(0.56, 0.68, b) for g, w, b in zip(gap, warp, big)]
        stone = [1 - smooth(0.2, 0.5, d) for d in chips]
        return ([0.3 + 0.3 * b + 0.16 * g + 0.1 * s - 0.2 * c for b, g, s, c in zip(big, grit, stone, crack)],
                [0.5 + 0.12 * g for g in grit], [0.45 * smooth(0.5, 0.8, b) for b in big],
                [0.35 * g + 0.5 * s - 1.4 * c for g, s, c in zip(grit, stone, crack)], 0.6)
    if name == "Ground":
        big, fine = fbm(4, 5, 21), fbm(48, 3, 22)
        near, _ = cells(64, 23)
        pick = fbm(20, 2, 24)
        stones = [(1 - smooth(0.16, 0.36, d)) * smooth(0.58, 0.68, p) for d, p in zip(near, pick)]
        grain = fbm(200, 2, 26)
        fine = [0.55 * f + 0.45 * g for f, g in zip(fine, grain)]
        return ([0.2 + 0.4 * b + 0.2 * f + 0.1 * s for b, f, s in zip(big, fine, stones)],
                [0.55 + 0.1 * f for f in fine], [smooth(0.5, 0.68, b) * (1 - s) for b, s in zip(fbm(6, 5, 25), stones)],
                [1.6 * b + 0.45 * f + 0.5 * s for b, f, s in zip(big, fine, stones)], 1.8)
    if name == "Plaster":
        big, fine = fbm(3, 5, 31), fbm(56, 3, 32)
        peel = [smooth(0.69, 0.72, v) for v in fbm(5, 5, 33)]
        streak = fbm(40, 2, 34)
        run = noise(64, 3, 35)
        return ([0.36 + 0.2 * b + 0.12 * f - 0.14 * p - 0.10 * smooth(0.55, 0.9, r) for b, f, p, r in zip(big, fine, peel, run)],
                [0.45 + 0.15 * f + 0.1 * p for f, p in zip(fine, peel)], peel,
                [0.15 * b + 0.25 * f + 0.1 * s - 0.9 * p for b, f, s, p in zip(big, fine, streak, peel)], 2.0)
    if name == "Brick":
        fine, big = fbm(48, 3, 41), fbm(4, 4, 42)
        rng = random.Random(43)
        tone = [[rng.random() for _ in range(4)] for _ in range(16)]
        bright, rough, mask, height = [], [], [], []
        for x, y, f, b in zip(xs, ys, fine, big):
            row = y // 32
            sx = (x + (64 if row % 2 else 0)) % S
            edge = min(sx % 128, 127 - sx % 128, y % 32, 31 - y % 32) + (f - 0.5) * 2.2
            body = smooth(1.2, 3.2, edge)
            bright.append(0.26 + 0.2 * f + 0.14 * b + (0.16 * tone[row][sx // 128] if body > 0.5 else 0.12))
            rough.append(0.5 + 0.1 * f)
            mask.append(1 - body)
            height.append(body * (0.9 + 0.15 * tone[row][sx // 128]) + 0.3 * f)
        return bright, rough, mask, height, 2.6
    if name == "Metal":
        streak, big = fbm(6, 4, 51, 0.7, 24), fbm(4, 4, 52)
        rust = [smooth(0.68, 0.76, v) for v in fbm(7, 5, 53)]
        scratch = [0.0] * n
        rng = random.Random(54)
        for _ in range(70):
            x, y, a, ln = rng.random() * S, rng.random() * S, rng.uniform(-0.5, 0.5), rng.randint(20, 130)
            for i in range(ln):
                scratch[int(y + math.sin(a) * i) % S * S + int(x + math.cos(a) * i) % S] = 1.0
        return ([0.36 + 0.16 * s + 0.16 * b + 0.2 * c - 0.08 * r for s, b, c, r in zip(streak, big, scratch, rust)],
                [0.36 + 0.2 * s + 0.35 * r - 0.1 * c for s, c, r in zip(streak, scratch, rust)], rust,
                [0.12 * s + 0.35 * r - 0.35 * c for s, r, c in zip(streak, rust, scratch)], 1.5)
    if name == "Corrugated":
        big, fine = fbm(4, 4, 61), fbm(32, 3, 62)
        run = noise(48, 4, 63)
        rust = [smooth(0.58, 0.72, 0.6 * v + 0.4 * r) for v, r in zip(fbm(5, 5, 64), run)]
        wave = [0.5 + 0.5 * math.sin(x * 2 * math.pi / 64) for x in range(S)]
        return ([0.3 + 0.16 * wave[x] + 0.18 * b + 0.06 * f - 0.08 * r for x, b, f, r in zip(xs, big, fine, rust)],
                [0.4 + 0.12 * f + 0.3 * r for f, r in zip(fine, rust)], rust,
                [3.4 * wave[x] + 0.2 * r + 0.1 * f for x, r, f in zip(xs, rust, fine)], 2.6)
    if name == "Rust":
        big, fine = fbm(5, 5, 71), fbm(40, 3, 72)
        flake = [smooth(0.5, 0.56, v) for v in fbm(9, 5, 73)]
        return ([0.2 + 0.34 * b + 0.24 * f for b, f in zip(big, fine)], [0.45 + 0.2 * f + 0.1 * k for f, k in zip(fine, flake)],
                [0.85 * k for k in flake], [0.3 * b + 0.35 * f + 0.4 * k for b, f, k in zip(big, fine, flake)], 2.4)
    if name == "Planks":
        grain = fbm(48, 4, 81, 0.6)
        line = noise(128, 4, 82)
        big = fbm(4, 4, 83)
        rng = random.Random(84)
        tone = [rng.random() for _ in range(8)]
        bright, rough, mask, height = [], [], [], []
        for x, y, g, l, b in zip(xs, ys, grain, line, big):
            e = min(x % 64, 63 - x % 64)
            board = smooth(0.5, 3, e)
            bright.append((0.2 + 0.22 * l + 0.1 * g + 0.2 * tone[x // 64] + 0.12 * b) * (0.35 + 0.65 * board))
            rough.append(0.5 + 0.15 * g)
            mask.append(smooth(0.5, 0.75, b) * 0.7)
            height.append(board + 0.35 * l + 0.2 * g)
        return bright, rough, mask, height, 2.2
    if name == "Fabric":
        fine, big = fbm(64, 2, 91), fbm(5, 4, 92)
        weave = [0.5 + 0.25 * math.sin(x * math.pi / 4) * (1 if (y // 8) % 2 else -1) + 0.25 * math.cos(y * math.pi / 4) for x, y in zip(xs, ys)]
        return ([0.3 + 0.16 * w + 0.12 * f + 0.2 * b for w, f, b in zip(weave, fine, big)], [0.58 + 0.08 * f for f in fine],
                [smooth(0.5, 0.7, b) for b in big], [0.5 * w + 0.2 * f + 0.6 * b for w, f, b in zip(weave, fine, big)], 1.6)
    raise KeyError(name)


NAMES = ["Concrete", "Asphalt", "Ground", "Plaster", "Brick", "Metal", "Corrugated", "Rust", "Planks", "Fabric"]


def write_png(path, channels):
    raw = bytearray()
    r, g, b = channels
    for y in range(S):
        raw.append(0)
        row = bytearray(S * 3)
        row[0::3], row[1::3], row[2::3] = r[y * S:(y + 1) * S], g[y * S:(y + 1) * S], b[y * S:(y + 1) * S]
        raw += row

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", S, S, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b""))


def byte(values):
    return bytearray(int(clamp(v) * 255 + 0.5) for v in values)


def write(name, folder):
    global S
    S = 1024 if name in ("Asphalt", "Ground") else 512  # these fill the screen and use no pixel sizes
    bright, rough, mask, height, strength = build(name)
    # Keep the average brightness neutral, so the tint colour means what it says.
    shift = 0.5 - sum(bright) / len(bright)
    write_png(os.path.join(folder, "T_LO_{}_D.png".format(name)), [byte(v + shift for v in bright), byte(rough), byte(mask)])
    nx, ny, nz = bytearray(S * S), bytearray(S * S), bytearray(S * S)
    for y in range(S):
        up, down = (y - 1) % S * S, (y + 1) % S * S
        row = y * S
        for x in range(S):
            dx = (height[row + (x + 1) % S] - height[row + (x - 1) % S]) * strength
            dy = (height[down + x] - height[up + x]) * strength
            k = 127.5 / math.sqrt(dx * dx + dy * dy + 1)
            i = row + x
            nx[i], ny[i], nz[i] = int(127.5 - dx * k), int(127.5 - dy * k), int(127.5 + k)
    write_png(os.path.join(folder, "T_LO_{}_N.png".format(name)), [nx, ny, nz])


def write_marks(folder):
    """The four marks, two by two: raven, chain, key, flame."""
    def inside(poly, x, y):
        hit, j = False, len(poly) - 1
        for i in range(len(poly)):
            (ax, ay), (bx, by) = poly[i], poly[j]
            if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
                hit = not hit
            j = i
        return hit

    def ring(x, y, cx, cy, rx, ry, w):
        return abs(math.hypot((x - cx) / rx, (y - cy) / ry) - 1) < w

    raven = [(.05, .42), (.2, .34), (.3, .3), (.4, .36), (.55, .22), (.95, .1), (.8, .34), (.92, .36), (.74, .5), (.82, .55), (.6, .64), (.7, .86), (.56, .78), (.46, .9), (.44, .68), (.3, .56), (.2, .44)]
    flame = [(.5, .04), (.62, .26), (.78, .42), (.82, .64), (.7, .86), (.5, .95), (.3, .86), (.18, .64), (.24, .46), (.34, .54), (.38, .3)]
    core = [(.5, .5), (.62, .68), (.6, .82), (.5, .88), (.4, .82), (.38, .68)]

    def ink(cell, x, y):
        if cell == 0:
            return inside(raven, x, y) and math.hypot(x - .24, y - .38) > .025
        if cell == 1:
            return ring(x, y, .3, .5, .2, .13, .28) or ring(x, y, .7, .5, .2, .13, .28) or (abs(y - .5) < .035 and .36 < x < .64)
        if cell == 2:
            return ring(x, y, .5, .24, .16, .16, .3) or (abs(x - .5) < .045 and .38 < y < .95) or (.5 < x < .72 and (abs(y - .88) < .04 or abs(y - .74) < .035))
        return inside(flame, x, y) and not inside(core, x, y)

    out = bytearray(S * S)
    half = S // 2
    for y in range(S):
        for x in range(S):
            out[y * S + x] = 255 if ink((y // half) * 2 + x // half, (x % half) / half, (y % half) / half) else 0
    write_png(os.path.join(folder, "T_LO_Marks.png"), [out, out, out])


if __name__ == "__main__":
    os.makedirs(sys.argv[1], exist_ok=True)
    for surface in sys.argv[2:] or NAMES:
        write(surface, sys.argv[1])
        print("wrote", surface)
