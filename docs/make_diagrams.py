"""Generate the README diagrams: python3 docs/make_diagrams.py docs"""
import colorsys
import math
import os
import random
import sys

OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)

BG = "#0f172a"
PANEL = "#1e293b"
GRID = "#334155"
TEXT = "#e2e8f0"
MUTED = "#94a3b8"
FOCUS = "#f59e0b"
NEIGH = "#38bdf8"
ATTRACT = "#4ade80"
REPEL = "#f43f5e"
FONT = "font-family='Segoe UI, Helvetica, Arial, sans-serif'"


def palette(count):
    """Same golden-angle hues as makeDefaultPalette() in SimulationSettings.cpp."""
    colors = []
    for i in range(count):
        hue = (i * 137.508) % 360.0
        r, g, b = colorsys.hsv_to_rgb(hue / 360.0, 0.85, 0.95)
        colors.append(f"#{int(r * 255):02x}{int(g * 255):02x}{int(b * 255):02x}")
    return colors


TYPES = palette(5)


def svg(w, h, body, defs=""):
    return (f"<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 {w} {h}' width='{w}' "
            f"height='{h}' {FONT}><defs>{defs}</defs>"
            f"<rect width='{w}' height='{h}' rx='16' fill='{BG}'/>{body}</svg>\n")


def text(x, y, s, size=16, color=TEXT, weight="normal", anchor="middle"):
    return (f"<text x='{x:.1f}' y='{y:.1f}' font-size='{size}' fill='{color}' "
            f"font-weight='{weight}' text-anchor='{anchor}'>{s}</text>")


def marker(mid, color):
    return (f"<marker id='{mid}' viewBox='0 0 10 10' refX='8' refY='5' markerWidth='5' "
            f"markerHeight='5' orient='auto-start-reverse'><path d='M0,0 L10,5 L0,10 z' "
            f"fill='{color}'/></marker>")


def arrow(x1, y1, x2, y2, color, w=3, mid="a"):
    return (f"<line x1='{x1:.1f}' y1='{y1:.1f}' x2='{x2:.1f}' y2='{y2:.1f}' "
            f"stroke='{color}' stroke-width='{w}' marker-end='url(#{mid})'/>")


def rect(x, y, w, h, fill, rx=10, extra=""):
    return f"<rect x='{x:.1f}' y='{y:.1f}' width='{w:.1f}' height='{h:.1f}' rx='{rx}' fill='{fill}' {extra}/>"


def dot(x, y, r, color, opacity=1.0):
    return f"<circle cx='{x:.1f}' cy='{y:.1f}' r='{r}' fill='{color}' fill-opacity='{opacity}'/>"


def save(name, content):
    with open(os.path.join(OUT, name), "w") as f:
        f.write(content)


# ---------------------------------------------------------------- 1. hero
def simulate(width, height, count, types, steps, seed, table=None):
    """A small Python version of World::update: 1/d² forces on a wrapping world."""
    rng = random.Random(seed)
    if table is None:
        table = [[rng.uniform(-1, 1) for _ in range(types)] for _ in range(types)]
    reach, repel, repulsion, strength, friction, core = 48.0, 7.0, 3.0, 10.0, 0.1, 2.5
    pos = [[rng.uniform(0, width), rng.uniform(0, height)] for _ in range(count)]
    vel = [[0.0, 0.0] for _ in range(count)]
    kind = [i % types for i in range(count)]
    cols, rows = int(width // reach), int(height // reach)
    cw, ch = width / cols, height / rows
    for _ in range(steps):
        cells = {}
        for i, (x, y) in enumerate(pos):
            cells.setdefault((int(x / cw) % cols, int(y / ch) % rows), []).append(i)
        for i, (x, y) in enumerate(pos):
            cx, cy = int(x / cw) % cols, int(y / ch) % rows
            ax = ay = 0.0
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for j in cells.get(((cx + dx) % cols, (cy + dy) % rows), ()):
                        ddx = pos[j][0] - x
                        ddy = pos[j][1] - y
                        ddx -= width * round(ddx / width)
                        ddy -= height * round(ddy / height)
                        d2 = ddx * ddx + ddy * ddy
                        if d2 < 1e-6 or d2 > reach * reach:
                            continue
                        force = -repulsion if d2 < repel * repel else table[kind[i]][kind[j]]
                        inv = 1.0 / math.sqrt(max(d2, core * core))
                        scale = force * strength * inv * inv * inv
                        ax += ddx * scale
                        ay += ddy * scale
            vel[i][0] = vel[i][0] * (1 - friction) + ax
            vel[i][1] = vel[i][1] * (1 - friction) + ay
        for i in range(count):
            pos[i][0] = (pos[i][0] + vel[i][0]) % width
            pos[i][1] = (pos[i][1] + vel[i][1]) % height
    return pos, kind


def hero():
    W, H = 960, 400
    pos, kind = simulate(W, H, 1400, len(TYPES), 420, 11)
    body = [f"<rect width='{W}' height='{H}' rx='16' fill='#05070d'/>"]
    for (x, y), k in zip(pos, kind):
        body.append(dot(x, y, 4.2, TYPES[k], 0.18))
        body.append(dot(x, y, 2.2, TYPES[k]))
    save("hero.svg", svg(W, H, "".join(body)))


# ---------------------------------------------------------------- 2. forces
def forces():
    W, H = 960, 420
    left, right, top, bottom = 90, 920, 60, 360
    max_d, repel, core, reach = 230.0, 20.0, 5.0, 200.0
    span = 4.2
    zero = top + (bottom - top) / 2

    def px(d):
        return left + d / max_d * (right - left)

    def py(f):
        return zero - f / span * (bottom - top) / 2

    def squash(value):
        """Log scale so the steep 1/d² core and the long tail both fit."""
        return math.copysign(math.log1p(abs(value)), value)

    def curve(attraction):
        points = []
        for step in range(1, 461):
            d = step * max_d / 460
            if d > reach:
                value = 0.0
            else:
                force = -3.0 if d < repel else attraction
                value = force * (repel / max(d, core)) ** 2
            points.append(f"{px(d):.1f},{py(squash(value)):.1f}")
        return " ".join(points)

    body = []
    body.append(rect(px(0), top, px(repel) - px(0), bottom - top, REPEL, 0, "fill-opacity='0.08'"))
    body.append(rect(px(repel), top, px(reach) - px(repel), bottom - top, ATTRACT, 0, "fill-opacity='0.05'"))
    body.append(f"<line x1='{left}' y1='{zero}' x2='{right}' y2='{zero}' stroke='{GRID}' stroke-width='2'/>")
    for d, label in ((core, ""), (repel, "repulsion 20"), (reach, "attraction range 200")):
        body.append(f"<line x1='{px(d):.1f}' y1='{top}' x2='{px(d):.1f}' y2='{bottom}' "
                    f"stroke='{GRID}' stroke-dasharray='5 5'/>")
        body.append(text(px(d), bottom + 22, label, 13, MUTED))
    body.append(f"<polyline points='{curve(1.0)}' fill='none' stroke='{ATTRACT}' stroke-width='3'/>")
    body.append(f"<polyline points='{curve(-1.0)}' fill='none' stroke='{NEIGH}' stroke-width='3'/>")
    body.append(text(W / 2, 34, "Force on a particle by distance to its neighbour", 20, TEXT, "bold"))
    body.append(text(left - 14, top + 10, "pull", 13, MUTED, anchor="end"))
    body.append(text(left - 14, bottom, "push", 13, MUTED, anchor="end"))
    body.append(text(px(60), py(1.0), "table value +1: attraction, 1/d²", 14, ATTRACT, anchor="start"))
    body.append(text(px(60), py(-1.0) + 10, "table value −1: repulsion from the table, 1/d²", 14, NEIGH, anchor="start"))
    body.append(text(px(repel) + 12, py(-3.2), "inside 20: always −3: three times the strongest table value", 14, REPEL, anchor="start"))
    body.append(text(px(core) + 6, top + 18, "clamped at the radius", 12, MUTED, anchor="start"))
    body.append(text(left - 14, zero + 5, "0", 13, MUTED, anchor="end"))
    body.append(text(W / 2, H - 12, "log scale · acceleration = direction · force · strength / max(d, radius)²", 14, MUTED))
    save("forces.svg", svg(W, H, "".join(body)))


# ---------------------------------------------------------------- 3. table
def table():
    W, H = 960, 410
    values = [[0.6, 0.8, -0.4, 0.0], [-0.7, 0.3, 0.9, -0.2], [0.1, -0.9, 0.5, 0.7], [0.0, 0.4, -0.6, 0.2]]
    size, ox, oy = 62, 116, 104
    body = [rect(20, 20, 420, H - 40, PANEL, 12)]
    body.append(text(230, 54, "Attraction table", 20, TEXT, "bold"))
    for i in range(4):
        body.append(dot(ox - 22, oy + i * size + size / 2, 10, TYPES[i]))
        body.append(dot(ox + i * size + size / 2, oy - 18, 10, TYPES[i]))
        for j in range(4):
            v = values[i][j]
            color = ATTRACT if v > 0 else REPEL
            x, y = ox + j * size, oy + i * size
            body.append(rect(x + 2, y + 2, size - 4, size - 4, color, 6, f"fill-opacity='{abs(v) * 0.85 + 0.05:.2f}'"))
            body.append(text(x + size / 2, y + size / 2 + 5, f"{v:+.1f}", 15, TEXT, "bold"))
    body.append(text(230, H - 34, "row = particle feeling the force · column = neighbour", 13, MUTED))

    body.append(rect(460, 20, 480, H - 40, PANEL, 12))
    body.append(text(700, 54, "Rules that are not symmetric make life", 20, TEXT, "bold"))
    defs = marker("g", ATTRACT) + marker("r", REPEL)
    a, b = (580, 170), (760, 170)
    body.append(arrow(a[0] + 18, a[1] - 14, b[0] - 22, b[1] - 14, ATTRACT, 3, "g"))
    body.append(arrow(b[0] + 18, b[1] + 14, b[0] + 70, b[1] + 14, REPEL, 3, "r"))
    body.append(dot(*a, 14, TYPES[0]))
    body.append(dot(*b, 14, TYPES[1]))
    body.append(text(670, 128, "red → green +0.8: red chases", 15, TEXT))
    body.append(text(760, 216, "green → red −0.7: green flees", 15, TEXT))
    body.append(text(700, 270, "One chases, the other runs: the pair travels", 15, MUTED))
    body.append(text(700, 296, "across the world. Groups of these rules build", 15, MUTED))
    body.append(text(700, 322, "cells, worms, orbits and swarms from scratch.", 15, MUTED))
    save("table.svg", svg(W, H, "".join(body), defs))


# ---------------------------------------------------------------- 4. grid
def grid():
    W, H = 960, 476
    cell, cols, rows, ox, oy = 44, 11, 8, 40, 70
    rng = random.Random(3)
    focus_col, focus_row = 5, 4
    body = [text(270, 40, "Cells are half the attraction range", 18, TEXT, "bold")]
    for r in range(rows):
        for c in range(cols):
            inside = abs(c - focus_col) <= 2 and abs(r - focus_row) <= 2
            fill = "#25324a" if inside else PANEL
            body.append(rect(ox + c * cell + 1, oy + r * cell + 1, cell - 2, cell - 2, fill, 4))
    for r in range(focus_row - 2, focus_row + 3):
        y = oy + r * cell + cell / 2
        body.append(f"<line x1='{ox + (focus_col - 2) * cell + 6}' y1='{y}' x2='{ox + (focus_col + 3) * cell - 6}' "
                    f"y2='{y}' stroke='{NEIGH}' stroke-opacity='0.35' stroke-width='10' stroke-linecap='round'/>")
    fx, fy = ox + focus_col * cell + cell / 2, oy + focus_row * cell + cell / 2
    body.append(f"<circle cx='{fx}' cy='{fy}' r='{2 * cell}' fill='none' stroke='{FOCUS}' stroke-width='2' stroke-dasharray='6 5'/>")
    for _ in range(70):
        x, y = rng.uniform(ox, ox + cols * cell), rng.uniform(oy, oy + rows * cell)
        near = math.hypot(x - fx, y - fy) <= 2 * cell
        body.append(dot(x, y, 3.5, NEIGH if near else MUTED, 1.0 if near else 0.5))
    body.append(dot(fx, fy, 7, FOCUS))
    body.append(text(270, oy + rows * cell + 30, "5 × 5 cells cover the whole range · each row is one run", 14, MUTED))

    sx, sy = 560, 70
    body.append(text(750, 40, "Counting sort, every frame", 18, TEXT, "bold"))
    steps = [
        ("1  count", "how many particles land in each cell"),
        ("2  prefix sum", "turns counts into each cell's start index"),
        ("3  scatter", "copy particles so each cell is contiguous"),
        ("4  forces", "each row of 5 cells = one slice of memory"),
        ("5  integrate", "friction, move, wrap around the edges"),
    ]
    for i, (title, sub) in enumerate(steps):
        y = sy + i * 64
        body.append(rect(sx, y, 380, 52, PANEL, 10))
        body.append(text(sx + 18, y + 22, title, 16, FOCUS if i == 3 else TEXT, "bold", "start"))
        body.append(text(sx + 18, y + 42, sub, 13, MUTED, anchor="start"))
    body.append(text(750, oy + rows * cell + 30, "forces and integrate run on every core with OpenMP", 14, MUTED))
    save("grid.svg", svg(W, H, "".join(body)))


# ---------------------------------------------------------------- 5. patterns
PATTERNS = ["Random", "Symmetric", "Clusters", "Snakes", "Chase",
            "Waves", "Spirals", "Gradient", "Stripes", "Ecosystems"]
SHAPED = PATTERNS[2:9]


def pattern_table(name, types, rng):
    """Same shapes as AttractionPattern.cpp: types on a ring, value by offset."""
    order = list(range(types))
    rng.shuffle(order)
    phase = rng.uniform(0.25, 0.75) * math.pi

    blocks = [rng.choice(SHAPED) for _ in range(4)]

    def shape(offset, kind=name, types=types):
        distance = min(offset, types - offset)
        angle = 2 * math.pi * offset / types
        if kind == "Clusters":
            return 1.0 if offset == 0 else -0.4 + 0.6 * rng.uniform(-1, 1)
        if kind == "Snakes":
            return 1.0 if offset == 0 else 0.2 if offset == 1 else 0.0
        if kind == "Chase":
            if offset == 0:
                return 0.4
            if offset == 1:
                return 0.8
            return -0.8 if offset == types - 1 else -0.1
        if kind == "Waves":
            return math.cos(angle)
        if kind == "Spirals":
            return math.cos(angle - phase)
        if kind == "Gradient":
            return 1.0 - 4.0 * distance / types
        return 1.0 if offset == 0 else 0.5 if offset % 2 == 0 else -0.5

    table = [[0.0] * types for _ in range(types)]
    for a in range(types):
        for b in range(types):
            if name in ("Random", "Symmetric"):
                table[a][b] = rng.uniform(-1, 1)
            elif name == "Ecosystems":
                size = (types + 3) // 4
                block = a // size
                members = min(size, types - block * size)
                value = shape((b - a) % members, blocks[block], members) + 0.25 if block == b // size else -0.1
                table[a][b] = max(-1.0, min(1.0, value + 0.1 * rng.uniform(-1, 1)))
            else:
                value = shape((order[b] - order[a]) % types) + 0.1 * rng.uniform(-1, 1)
                table[a][b] = max(-1.0, min(1.0, value))
    if name == "Symmetric":
        for a in range(types):
            for b in range(a):
                table[a][b] = table[b][a]
    return table


def ecosystem_colors(types):
    """One hue family per block of 4 types, so each ecosystem is easy to spot."""
    colors = []
    for k in range(types):
        hue = [0, 120, 210, 300][k // 4] + (k % 4) * 12
        r, g, b = colorsys.hsv_to_rgb(hue / 360, 0.85, 0.65 + 0.1 * (k % 4))
        colors.append(f"#{int(r * 255):02x}{int(g * 255):02x}{int(b * 255):02x}")
    return colors


def patterns():
    W, H, cols = 960, 1035, 3
    pw, ph, gap, types = 300, 210, 15, 6
    body = []
    for i, name in enumerate(PATTERNS):
        ox = gap + (i % cols) * (pw + gap)
        oy = gap + (i // cols) * (ph + 30 + gap)
        wide = name == "Ecosystems"
        width, kinds = (W - 2 * gap, 16) if wide else (pw, types)
        colors = ecosystem_colors(kinds) if wide else palette(kinds)
        table_ = pattern_table(name, kinds, random.Random(i + 1))
        count, steps = (1600, 500) if wide else (330, 320)
        pos, kind = simulate(width, ph, count, kinds, steps, 40 + i, table_)
        body.append(rect(ox, oy, width, ph + 30, "#05070d", 10))
        for (x, y), k in zip(pos, kind):
            body.append(dot(ox + x, oy + 30 + y, 3.2, colors[k], 0.2))
            body.append(dot(ox + x, oy + 30 + y, 1.7, colors[k]))
        title = "Ecosystems · 16 types in 4 blocks of 4, coloured by block" if wide else name
        body.append(text(ox + 12, oy + 22, title, 15, TEXT, "bold", "start"))
    save("patterns.svg", svg(W, H, "".join(body)))


hero()
forces()
table()
grid()
patterns()
