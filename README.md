<div align="center">

# 🧬 ParticleLifeCpp

**Thousands of coloured particles, one table of likes and dislikes, and life-like patterns from nothing.**

Pick how each colour feels about every other colour and watch cells, worms and swarms build themselves.

> 🧪 **You are on `perf/soa-forces`**, the experimental branch: SIMD forces on the CPU and a full GPU path with compute shaders. [`main`](https://github.com/gecarval/ParticleLifeCpp) has the stable CPU-only version.

<img src="docs/hero.svg" alt="Coloured particles clumping into small clusters and chains" width="100%" />

<sub>Illustration made with a small Python version of the same rules (<code>docs/make_diagrams.py</code>), not a screenshot of the app.</sub>

<p>
<img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white" />
<img alt="raylib" src="https://img.shields.io/badge/raylib-5.5-black?logo=raylib" />
<img alt="OpenMP" src="https://img.shields.io/badge/OpenMP-SIMD-4b8bbe" />
<img alt="OpenGL" src="https://img.shields.io/badge/OpenGL-compute%20shaders-5586a4?logo=opengl&logoColor=white" />
<img alt="nlohmann/json" src="https://img.shields.io/badge/nlohmann%2Fjson-settings-orange" />
<img alt="License" src="https://img.shields.io/github/license/gecarval/ParticleLifeCpp?color=green" />
</p>
<p>
<img alt="Code size" src="https://img.shields.io/github/languages/code-size/gecarval/ParticleLifeCpp?color=lightblue" />
<img alt="Top language" src="https://img.shields.io/github/languages/top/gecarval/ParticleLifeCpp?color=blue" />
<img alt="Last commit" src="https://img.shields.io/github/last-commit/gecarval/ParticleLifeCpp?color=green" />
</p>

[Quick start](#-quick-start) · [The rules](#-the-rules) · [Patterns](#-attraction-patterns) · [Settings](#-settings) · [Controls](#-controls) · [Experiments](#-experiments-to-try) · [Under the hood](#-under-the-hood) · [GPU](#-the-gpu-path) · [Performance](#-performance)

</div>

---

## ✨ Why this project

Particle Life has no genome, no goals and no planner. Every particle follows one rule: *push or pull the particles near me, by an amount that depends only on our two colours*. Because the table of amounts is not symmetric (red can love green while green hates red), energy keeps flowing and the world never settles. Membranes, cells that split, hunters and prey all appear on their own.

This version is written for **scale and for playing**: up to **1 000 000 particles** in a world up to **100 000 × 100 000**, every setting live in an in-game panel, and everything you pick saved to JSON.

## 🚀 Quick start

```bash
git clone https://github.com/gecarval/ParticleLifeCpp.git
cd ParticleLifeCpp
make -j"$(nproc)"     # raylib, raylib-cpp and nlohmann/json are bundled
./particlelife        # or: make run
```

> **Requirements:** `g++` with C++20 and OpenMP, `make`, and a Linux desktop with OpenGL 3.3 (X11, or Wayland through XWayland).
> The GPU path also needs OpenGL 4.3, or 3.3 with the `ARB_compute_shader` and `ARB_shader_storage_buffer_object` extensions (any recent NVIDIA, AMD or Intel driver). Without them the app falls back to the CPU on its own.
> Other targets: `make re`, `make clean`, `make debug` (runs under Valgrind), `make help`.

## 🧲 The rules

<img src="docs/forces.svg" alt="Force by distance: strong push inside the repulsion range, then a 1/d² pull or push from the table up to the attraction range" width="100%" />

For every pair of particles closer than the **attraction range**:

| Distance | Force | Why |
|---|---|---|
| below the **particle size** | clamped to the value at the size | no infinite kick when two particles overlap |
| below the **repulsion range** | always **−3** (push) | three times the strongest table value, so particles never collapse into a point |
| up to the **attraction range** | the **table value** for the two colours, from −1 to +1 | this is where the behaviour comes from |
| beyond it | 0 | lets the grid skip far particles |

Both pull and push get **stronger the closer the particles are**: the acceleration is `direction · force · strength / max(d, size)²`, a 1/d² law like gravity. Then each frame every particle keeps `1 − friction` of its velocity, moves, and wraps around the edges, so the world has no walls.

<img src="docs/table.svg" alt="A 4 by 4 attraction table and how an asymmetric pair chases itself" width="100%" />

## 🎨 Attraction patterns

A fully random table is a lottery. The **Pattern** dropdown on the Table tab builds the table from a shape instead: the types sit on a ring, and each value depends on how far apart two types are on it. Every pattern adds a little noise and shuffles which colour sits where, so **Generate again** gives a new world with the same character.

<img src="docs/patterns.svg" alt="Nine small simulations, one per pattern, then two wide Ecosystems runs with the same four blocks: kept separate, and linked by Chase, Stripes and Symmetric" width="100%" />

<sub>Snapshots from the Python version of the rules in <code>docs/make_diagrams.py</code>: 6 types per panel; the two Ecosystems runs use 16 types, the same four block patterns and the same start, so the only difference is the links.</sub>

| Pattern | How the table is built | What to expect |
|---|---|---|
| **Random** | every value from −1 to +1 | anything; the classic lottery |
| **Symmetric** | random, but `[a][b]` = `[b][a]` | no energy flows, so it settles into still crystals |
| **Clusters** | each type loves itself, mildly dislikes the rest | one-colour cells that bump into each other |
| **Snakes** | loves itself, a little pull to the next type on the ring | chains that link colour to colour |
| **Chase** | pulls toward the next type, flees the previous one | rock-paper-scissors hunts that never stop |
| **Waves** | `cos` of the ring distance: like near colours, dislike far ones | colour-banded strings and rings |
| **Spirals** | the same wave, shifted by a random phase | one-sided rules, so groups keep turning and drifting |
| **Gradient** | falls linearly from +1 (same type) to −1 (opposite side of the ring) | chains and cells where colours line up in ring order |
| **Stripes** | every other type on the ring attracts, the ones between repel | two mixed teams that avoid each other |
| **Ecosystems** | the types split into 4 blocks on the diagonal (8 × 8 at 32 types), each filled by its own pattern plus a small pull inside it; blocks push each other away a little | separate worlds that share the space but keep apart |

Ecosystems shines with many types: set **Particle types** to 32 and the table becomes four 8 × 8 worlds side by side. Four **Ecosystem** dropdowns then pick what fills each block: *Any shape* (a random shaped pattern each time) or any pattern above, even **Ecosystems** again for worlds inside a world. Six **Link** dropdowns (1 – 2, 1 – 3, … 3 – 4) set how each pair of ecosystems treats the other: *Separate* keeps them apart with a small push, or any pattern links them. A link treats the two ecosystems as one group with their types alternating and keeps only the cells where one acts on the other, so *Stripes* makes them alternately chase and avoid each other, *Symmetric* makes the attraction mutual, and *Ecosystems* builds small mixed groups across both. Changing one ecosystem or one link regenerates only those cells, and the **Regenerate** button under each ecosystem or link rolls just that part again with its current pattern; the rest of the table, hand edits included, stays as it was. Switch **Colours** to *By ecosystem* to give each block its own hue family (reds, yellow-greens, cyans, purples), like the gallery above.

## 🧰 Settings

Press `Tab` to open the panel. Every change applies live.

| Tab | Setting | Default | Range |
|---|---|---:|---:|
| **Particles** | Particle types | 4 | 1 – 32 |
| | Particle size | 5 | 1 – 50 |
| | Particle count | 2 000 | 100 – 1 000 000 |
| | *Respawn particles* | | |
| **Forces** | Force strength | 50 | 0 – 500 |
| | Attraction range | 200 | 0 – 500 |
| | Repulsion range | 20 | 0 – 100 |
| | Repulsion strength | 3 | 0 – 10 |
| | Friction | 0.1 | 0 – 1 |
| | *Reset forces* back to the defaults above | | |
| **World** | World width × height | 4 000 × 3 000 | 500 – 100 000 |
| | *Fit camera to world* · *Toggle debug view* · *Save / Load settings* | | |
| **Table** | Attraction table, one cell per colour pair | random | −1 – +1 |
| | Pattern | Random | 10 patterns |
| | Ecosystem 1 – 4 (with Ecosystems) | Any shape | any pattern |
| | Link 1 – 2 … 3 – 4 (with Ecosystems) | Separate | any pattern |
| | *Regenerate* under each ecosystem and link | | |
| | *Generate again* with the same pattern | | |
| | Colours: Default / By ecosystem | Default | |
| **Display** | Resolution | 1280 × 720 | 720p to 4K |
| | Fullscreen · FPS limit | off · 60 | up to 1 000 |
| | Compute: GPU / CPU | GPU | |

**Save settings** writes `settings.json` (world, particles, forces, table, pattern, ecosystem patterns and links, colours and the colour mode) and `display.json` (resolution, fullscreen, FPS, debug view, panel scale, compute) next to the binary. **Load settings** reads them back and respawns only if the particle count changed.

## 🎮 Controls

<table>
<tr><th>📷 Camera</th><th>🖱️ Panel and table</th></tr>
<tr><td valign="top">

| Input | Action |
|---|---|
| `W` `A` `S` `D` / arrows | Pan |
| Mouse wheel | Zoom at the cursor |
| `Q` / `E` (or `-` / `+`) | Zoom out / in |
| `RMB` or `MMB` drag | Pan with the mouse |

</td><td valign="top">

| Input | Action |
|---|---|
| `Tab` | Show / hide the settings panel |
| Drag the panel title | Move the panel |
| Drag the panel's corner grip | Scale the panel, 0.75× to 3× (handy on 4K); it lights up under the mouse |
| `F3` | Debug view: ranges and force lines (runs on the CPU) |
| `RMB` click | Quick menu (generate, respawn, save…) |
| Wheel on a table cell | Raise / lower that value |
| `RMB` on a table cell | Set it to 0 |
| Click a slider value | Type an exact number, `Enter` to apply |
| Wheel on an open dropdown | Scroll a list that does not fit on screen |

</td></tr>
</table>

## 🧪 Experiments to try

- **Symmetric world.** Pick the **Symmetric** pattern. The motion dies down into still crystals. Then change one cell so `[a][b]` ≠ `[b][a]` and watch it come back to life.
- **Hunter and prey.** Two types: red → green `+1`, green → red `−1`, both to themselves `+0.3`. Do red packs chase green packs across the map?
- **Membranes.** One type that likes itself `+1` and a second that likes the first a little `+0.2` but dislikes itself. Does the second wrap around the first like a skin?
- **No friction.** Drop friction toward 0. Clusters start to vibrate and burst; how low can it go before everything is gas?
- **Four worlds in one.** 32 types, **Ecosystems** pattern, 100 000 particles in a 20 000 × 15 000 world. Do the four ecosystems end up in separate regions, or keep passing through each other?
- **Bigger worlds.** 200 000 particles in a 4 000 × 3 000 world is a dense soup. Spread them over 40 000 × 30 000 and many separate colonies appear, and it runs faster too.
- **Look inside.** Use a few hundred particles and press `F3` to see each particle's ranges and the lines of every pull and push.

## 🔧 Under the hood

<img src="docs/grid.svg" alt="Uniform grid with cells half the attraction range; a particle reads the 5 by 5 cells around it, one memory run per row" width="100%" />

Comparing every particle with every other one is a trillion checks per frame at 1 000 000 particles. Instead, the world is split into a **uniform grid** whose cells are **half the attraction range**, rebuilt every frame with a **counting sort**: count particles per cell, prefix-sum the counts into start indices, and scatter the particles so each cell sits in one contiguous slice. A particle then reads only the 5 × 5 cells around it. Half-size cells hug the attraction circle more tightly than 3 × 3 cells of full size, so fewer far particles are checked for nothing.

Because a cell's row neighbours are stored next to each other, each of the 5 rows is read as **one run of memory** instead of 5 separate cells (unless it wraps around the world edge). Forces run on every core with OpenMP in chunks of 64 particles, handed out dynamically so dense clusters do not stall one thread.

**SoA + SIMD.** Before the force loop, each particle's neighbour runs are copied into flat arrays of x, y and type (structure of arrays). The inner loop then has no branches on memory layout and compiles to vector instructions with `#pragma omp simd reduction`, several neighbours per instruction (8 floats wide with AVX2).

```
ParticleLifeCpp/
├── src/main.cpp              window, main loop
├── classes/
│   ├── core/                 Object, the shared base class
│   ├── game/                 simulation and managers
│   │   ├── World             particles, force step, integration, drawing
│   │   ├── GpuSimulation     compute passes, buffers, instanced draw
│   │   ├── GpuShaders        the GLSL sources
│   │   ├── GLFunctions       loads the GL 4.3 functions raylib does not
│   │   ├── SpatialGrid       counting-sort uniform grid
│   │   ├── Particle          the force law
│   │   ├── SimulationSettings  forces, table, colours, limits, JSON
│   │   ├── DisplaySettings   resolution, fullscreen, FPS, JSON
│   │   ├── Interface         tabs, quick menu, save / load
│   │   ├── PanelBuilder      declares the settings pages
│   │   ├── AttractionMatrix  the editable attraction table
│   │   ├── AttractionPattern table generators (Waves, Ecosystems…)
│   │   └── CameraController  pan and zoom
│   └── ui/                   reusable widget library (see classes/ui/README.md):
│                             FlexBox, TabBar, Slider, Dropdown, Button,
│                             ContextMenu, Focus
├── include/                  bundled raylib, raylib-cpp, nlohmann/json
├── lib/                      prebuilt raylib 5.5
└── docs/                     README diagrams (python3 docs/make_diagrams.py docs)
```

## 🎮 The GPU path

<img src="docs/gpu.svg" alt="GPU frame: clear, count, scan, scatter, step and draw passes over storage buffers" width="100%" />

With **Compute: GPU** on, the whole frame runs in compute shaders and the particles stay in video memory. The grid is the same counting sort as on the CPU: `count` files each particle into its cell with `atomicAdd`, `scan` turns the counts into start indices, and `scatter` writes a sorted copy. `step` then applies the same 1/d² rule over the same 5 × 5 cells, one thread per particle, and writes the new positions.

Drawing reads those positions straight from the storage buffer: one `glDrawArraysInstanced` call draws every particle as a small quad, and the fragment shader cuts an anti-aliased disc out of it. Discs never shrink below about one pixel, so zoomed-out worlds stay visible.

raylib only creates an OpenGL 3.3 context, so the compute functions are loaded at runtime through GLFW and the shaders use the ARB extensions when the context is not 4.3. If anything is missing, `GpuSimulation::create` returns nothing and the app quietly runs on the CPU. Particles are copied back to the CPU only when needed, such as for the debug view or a respawn.

## 📈 Performance

<img src="docs/bench.svg" alt="Bar chart, log scale: time per step for CPU grid, CPU SoA with SIMD, and GPU at 2k, 20k, 100k and 200k particles" width="100%" />

Median time of one simulation step with the default forces in the default 4 000 × 3 000 world. CPU: 4-core Intel i5-4440. GPU: NVIDIA RTX 3050.

| Particles | CPU grid (`main`) | CPU SoA + SIMD | GPU compute |
|---:|---:|---:|---:|
| 2 000 | 0.33 ms | 0.31 ms | 0.07 ms |
| 20 000 | 16.6 ms | 6.6 ms | 0.31 ms |
| 100 000 | 399 ms | 91.5 ms | 3.7 ms |
| 200 000 | 1 611 ms | 332 ms | 14.1 ms |

On the GPU, 200 000 particles step at about 70 times per second, more than 100 times faster than the CPU grid on `main`. Cost grows with how many neighbours each particle has, so the same count in a bigger world is much cheaper. In a 40 000 × 30 000 world, 1 000 000 particles step in about 0.9 s on the CPU grid and 0.22 s with SoA + SIMD.

## 📚 Further reading

- Jeffrey Ventrella, [*Clusters*](https://www.ventrella.com/Clusters/), the original particle-life idea
- Tom Mohr, [*Particle Life*](https://particle-life.com/)
- Built with [raylib](https://www.raylib.com/), [raylib-cpp](https://github.com/RobLoach/raylib-cpp) and [nlohmann/json](https://github.com/nlohmann/json)

---

<div align="center">

Released under the [MIT License](./LICENSE) · Made by [Gerson Carvalho](https://github.com/gecarval)

</div>
