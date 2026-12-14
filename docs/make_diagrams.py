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


def ecosystem_size(types):
    return max(1, (types + 3) // 4)


def fill_pattern(table, first, name, types, rng, blocks=None, links=None):
    """Port of AttractionPattern::fill: fills the square of the table at first."""
    if name in ("Random", "Symmetric"):
        for a in range(types):
            for b in range(types):
                table[first + a][first + b] = rng.uniform(-1, 1)
        if name == "Symmetric":
            for a in range(types):
                for b in range(a):
                    table[first + a][first + b] = table[first + b][first + a]
    elif name == "Ecosystems" and types > 1:
        fill_ecosystems(table, first, types, rng, blocks or ["Any shape"] * 4,
                        links or {})
    else:
        fill_shaped(table, first, name, types, rng)


def fill_shaped(table, first, name, types, rng):
    order = list(range(types))
    rng.shuffle(order)
    phase = rng.uniform(0.25, 0.75) * math.pi

    def shape(offset):
        distance = min(offset, types - offset)
        angle = 2 * math.pi * offset / types
        if name == "Clusters":
            return 1.0 if offset == 0 else -0.4 + 0.6 * rng.uniform(-1, 1)
        if name == "Snakes":
            return 1.0 if offset == 0 else 0.2 if offset == 1 else 0.0
        if name == "Chase":
            if offset == 0:
                return 0.4
            if offset == 1:
                return 0.8
            return -0.8 if offset == types - 1 else -0.1
        if name == "Waves":
            return math.cos(angle)
        if name == "Spirals":
            return math.cos(angle - phase)
        if name == "Gradient":
            return 1.0 - 4.0 * distance / types
        if name == "Stripes":
            return 1.0 if offset == 0 else 0.5 if offset % 2 == 0 else -0.5
        return rng.uniform(-1, 1)

    for a in range(types):
        for b in range(types):
            value = shape((order[b] - order[a]) % types) + 0.1 * rng.uniform(-1, 1)
            table[first + a][first + b] = max(-1.0, min(1.0, value))


def resolve(choice, rng):
    return rng.choice(SHAPED) if choice == "Any shape" else choice


def interleaved_slot(member, own, other, side):
    shared = min(own, other)
    return 2 * member + side if member < shared else 2 * shared + (member - shared)


def fill_ecosystems(table, first, types, rng, blocks, links):
    """Blocks on the diagonal get their own pattern plus a small pull; each
    pair is Separate (a small push) or linked by a pattern on both sides."""
    size = ecosystem_size(types)
    count = (types + size - 1) // size
    members = [min(size, types - k * size) for k in range(count)]
    for a in range(count):
        start = first + a * size
        fill_pattern(table, start, resolve(blocks[a], rng), members[a], rng)
        for i in range(start, start + members[a]):
            for j in range(start, start + members[a]):
                table[i][j] = min(table[i][j] + 0.25, 1.0)
        for b in range(a + 1, count):
            link = links.get((a, b), "Separate")
            pair = [[0.0] * 32 for _ in range(32)]
            if link == "Separate":
                pair = [[-0.1 + 0.1 * rng.uniform(-1, 1) for _ in range(32)] for _ in range(32)]
            else:
                fill_pattern(pair, 0, resolve(link, rng), members[a] + members[b], rng)
            for r in range(members[a]):
                for c in range(members[b]):
                    sa = interleaved_slot(r, members[a], members[b], 0)
                    sb = interleaved_slot(c, members[b], members[a], 1)
                    table[start + r][first + b * size + c] = pair[sa][sb]
                    table[first + b * size + c][start + r] = pair[sb][sa]


def pattern_table(name, types, rng, blocks=None, links=None):
    table = [[0.0] * 32 for _ in range(32)]
    fill_pattern(table, 0, name, types, rng, blocks, links)
    return [row[:types] for row in table[:types]]


def ecosystem_colors(types):
    """Same as makeEcosystemPalette in SimulationSettings.cpp."""
    size = ecosystem_size(types)
    colors = []
    for k in range(types):
        shade = (k % size) / (size - 1) if size > 1 else 0.5
        hue = (90 * (k // size) + 40 * (shade - 0.5) + 360) % 360
        value = 0.95 if k % 2 == 0 else 0.75
        r, g, b = colorsys.hsv_to_rgb(hue / 360, 0.85, value)
        colors.append(f"#{int(r * 255):02x}{int(g * 255):02x}{int(b * 255):02x}")
    return colors


# The two wide panels: separate ecosystems, then the same blocks linked.
WIDE_BLOCKS = ["Clusters", "Waves", "Snakes", "Gradient"]
WIDE = [
    ("Ecosystems · Clusters, Waves, Snakes, Gradient, kept separate", {}),
    ("Ecosystems · linked: 1 – 2 Chase, 2 – 3 Stripes, 3 – 4 Symmetric",
     {(0, 1): "Chase", (1, 2): "Stripes", (2, 3): "Symmetric"}),
]


def gallery_panel(body, ox, oy, width, title, table_, kinds, colors, count, steps, seed):
    pos, kind = simulate(width, 210, count, kinds, steps, seed, table_)
    body.append(rect(ox, oy, width, 240, "#05070d", 10))
    for (x, y), k in zip(pos, kind):
        body.append(dot(ox + x, oy + 30 + y, 3.2, colors[k], 0.2))
        body.append(dot(ox + x, oy + 30 + y, 1.7, colors[k]))
    body.append(text(ox + 12, oy + 22, title, 15, TEXT, "bold", "start"))


def patterns():
    W, H, cols = 960, 1290, 3
    pw, gap, types = 300, 15, 6
    body = []
    shaped = PATTERNS[:-1]
    for i, name in enumerate(shaped):
        ox = gap + (i % cols) * (pw + gap)
        oy = gap + (i // cols) * (240 + gap)
        table_ = pattern_table(name, types, random.Random(i + 1))
        gallery_panel(body, ox, oy, pw, name, table_, types, palette(types), 330, 320, 40 + i)
    for k, (title, links) in enumerate(WIDE):
        oy = gap + (len(shaped) // cols + k) * (240 + gap)
        table_ = pattern_table("Ecosystems", 16, random.Random(10), WIDE_BLOCKS, links)
        gallery_panel(body, gap, oy, W - 2 * gap, title, table_, 16,
                      ecosystem_colors(16), 1600, 500, 49)
    save("patterns.svg", svg(W, H, "".join(body)))


# ---------------------------------------------------------------- 6. gpu
def gpu():
    W, H = 960, 330
    defs = marker("m", MUTED)
    passes = [
        ("clear", "zero the cell counts"),
        ("count", "atomicAdd per cell"),
        ("scan", "prefix sum, 1 workgroup"),
        ("scatter", "sort by cell"),
        ("step", "forces + move + wrap"),
        ("draw", "one instanced call"),
    ]
    body = [text(W / 2, 40, "One frame on the GPU: particles never leave video memory", 20, TEXT, "bold")]
    bw, gap, y = 136, 20, 90
    for i, (title, sub) in enumerate(passes):
        x = 22 + i * (bw + gap)
        last = i == len(passes) - 1
        body.append(rect(x, y, bw, 96, PANEL, 12, f"stroke='{FOCUS if last else NEIGH}' stroke-opacity='0.6'"))
        body.append(text(x + bw / 2, y + 42, title, 18, FOCUS if last else TEXT, "bold"))
        body.append(text(x + bw / 2, y + 68, sub, 12, MUTED))
        if not last:
            body.append(arrow(x + bw + 2, y + 48, x + bw + gap - 2, y + 48, MUTED, 2, "m"))
    body.append(rect(22, 222, W - 44, 64, "#25324a", 12))
    body.append(text(W / 2, 250, "Storage buffers: state A/B (position, velocity) · types · cell counts · cell starts · attraction table", 14, TEXT))
    body.append(text(W / 2, 272, "the step reads the sorted copy B and writes A, which the vertex shader reads to place each disc", 13, MUTED))
    body.append(text(W / 2, H - 14, "compute shaders through ARB extensions on raylib's OpenGL 3.3 context, or native 4.3", 13, MUTED))
    save("gpu.svg", svg(W, H, "".join(body), defs))


# ---------------------------------------------------------------- 7. bench
def bench():
    """Median ms per step, 4000 x 3000 world, default forces, i5-4440 and RTX 3050."""
    W, H = 960, 440
    counts = ["2 000", "20 000", "100 000", "200 000"]
    series = [
        ("CPU grid (main)", "#0284c7", [0.333, 16.6, 399, 1611]),
        ("CPU SoA + SIMD", "#d97706", [0.306, 6.58, 91.5, 332]),
        ("GPU compute", "#db2777", [0.071, 0.310, 3.74, 14.1]),
    ]
    left, right, top, bottom = 90, 930, 80, 370
    low, high = -2, 4

    def py(ms):
        return bottom - (math.log10(ms) - low) / (high - low) * (bottom - top)

    body = [text(left, 34, "Time per simulation step (lower is better)", 20, TEXT, "bold", "start")]
    for exp in range(low, high + 1):
        y = py(10 ** exp)
        label = f"{10 ** exp:g} ms"
        body.append(f"<line x1='{left}' y1='{y:.1f}' x2='{right}' y2='{y:.1f}' stroke='{GRID}' stroke-width='1'/>")
        body.append(text(left - 10, y + 4, label, 12, MUTED, anchor="end"))
    group = (right - left) / len(counts)
    bar = 46
    for g, count in enumerate(counts):
        gx = left + g * group + (group - 3 * bar - 4) / 2
        for k, (_, color, values) in enumerate(series):
            ms = values[g]
            x, y = gx + k * (bar + 2), py(ms)
            body.append(f"<path d='M{x:.1f},{bottom} V{y + 4:.1f} Q{x:.1f},{y:.1f} {x + 4:.1f},{y:.1f} "
                        f"H{x + bar - 4:.1f} Q{x + bar:.1f},{y:.1f} {x + bar:.1f},{y + 4:.1f} V{bottom} Z' fill='{color}'/>")
            body.append(text(x + bar / 2, y - 6, f"{ms:g}", 11, TEXT))
        body.append(text(left + g * group + group / 2, bottom + 22, f"{count} particles", 14, TEXT))
    x = left
    for name, color, _ in series:
        body.append(rect(x, 50, 12, 12, color, 3))
        body.append(text(x + 18, 60, name, 13, MUTED, anchor="start"))
        x += 40 + len(name) * 7
    body.append(text(right, H - 14, "log scale · 4000 × 3000 world · default forces · i5-4440 (4 cores) · RTX 3050", 12, MUTED, anchor="end"))
    save("bench.svg", svg(W, H, "".join(body)))


hero()
forces()
table()
grid()
patterns()
gpu()
bench()
