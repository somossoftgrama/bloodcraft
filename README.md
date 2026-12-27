# Bloodcraft

A 3D voxel sandbox game (Minecraft-inspired) written from scratch in **Blood** (`0.0.23`), compiling to a **24 KB WebAssembly** module (`bloodcraft.wasm`) and a **native static library** (`libbloodcraft.a` + C runner) with zero external runtime dependencies.

![Bloodcraft Screenshot](preview.png)

## Screenshots & Gameplay

- **Gameplay video (16s, 35 FPS + synthesized stereo audio):** [`bloodcraft_gameplay_v2.mp4`](bloodcraft_gameplay_v2.mp4)

| Daylight Exploration | Mining Blocks | Building & Torches at Dusk |
| :---: | :---: | :---: |
| ![Daylight](screenshots/01_daylight.png) | ![Mining](screenshots/02_mining.png) | ![Build & Torches](screenshots/03_night_build.png) |

## Architecture

Bloodcraft follows a zero-heap, single-state `@repr(C)` architecture (`G` struct in `types.blood`, `500,740` bytes total). The host (browser WASM or native C) allocates one zeroed `G` buffer and invokes the single exported entry point `tick(mut g: G, keys: u32, dyaw: f32, dpitch: f32, slot: u32)` at 35 Hz.

### Project Layout

| File | Responsibility |
| :--- | :--- |
| `package.blood` | Package manifest (`bloodcraft.main`) and FFI export declaration (`tick`). |
| `types.blood` | Shared constants, block IDs, key/SFX bitmasks, `Particle`, `@repr(C) pub struct G`, and world index helpers (`world_idx`, `in_bounds`, `get_block`, `set_block`, `is_solid`, `is_opaque`). |
| `world.blood` | Deterministic 2D/3D smoothstep value noise & fBm terrain generator (`64x48x64` voxel grid), biomes (grassland, desert, snowy peaks), water (`y <= 16`), 3D caves, trees, and a starter cobble/wood shelter with torches. |
| `render.blood` | Procedural `16x16` RGBA texture generator (`12` block types x `3` faces) and `320x200` 3D DDA voxel raycaster with day/night sky gradient, directional face shading, torch neighborhood glow, distance fog, water tint, alpha-tested glass, target block highlight, and 3D particles. |
| `physics.blood` | 3D DDA aim raycast (`update_aim` up to `6.0` blocks), FPS movement, AABB collision resolution per axis (`0.56 x 1.75`), gravity, water swimming, fly mode toggle, and block breaking/placing with overlap protection. |
| `hud_audio.blood` | Particle physics (`step_particles`), HUD renderer (`render_hud`: crosshair, 9-slot textured hotbar, fly/day-time indicators, underwater tint), and 44.1 kHz stereo procedural audio synthesizer (`synth_audio`). |
| `main.blood` | `@export("tick")` game loop orchestrator and CLI entry point. |
| `tests.blood` | Unit tests, `std.Tape` property/fuzz tests (`blood test --engine vm`), and `std.perf.Bencher` benchmarks (`blood bench`). |
| `build.sh` | Builds `bloodcraft.wasm`, extracts `@repr(C)` field offsets from `types.blood` into `index.html`, builds `libbloodcraft.a`, and links `bloodcraft_native`. |
| `index.html` | HTML5 Canvas (`320x200` crisp pixelated scaling), Pointer Lock FPS controls, WebAudio ring playback, and `localStorage` + `.bcworld` binary save/load. |
| `serve.js` | Zero-dependency Node.js static server (`PORT=9121` or `9120`). |
| `native_runner.c` | Heap-allocated C host for `--bench N` and `--dump <raw.bin> N` (raw RGB24 frames for FFmpeg). |

### Memory Layout (`@repr(C) pub struct G`)

Offsets are automatically computed by `build.sh` from `types.blood` and injected into `index.html`:

- `PX_OFF`: `16` bytes (player position `px`, `py`, `pz`)
- `WORLD_OFF`: `38,052` bytes (`64 x 48 x 64` = `196,608` bytes `u8` voxel array)
- `OUT_OFF`: `234,660` bytes (`320 x 200 x 4` = `256,000` bytes RGBA framebuffer)
- `AUD_OFF`: `490,660` bytes (`1260 x 2` = `2,520` `f32` stereo audio samples per tick)
- `SIZE`: `500,740` bytes total state struct

## Features

1. **Procedural Voxel World (`64 x 48 x 64`):**
   - Grassland, desert, and snow biomes driven by 2D fBm height/biome noise.
   - Water level at `y = 16` with sandy shores, subsurface dirt/stone strata, and 3D carved caves below `y = 18`.
   - Starter shelter at `(32, surface_y, 32)` with wood beams, glass windows, and glowing torches.
2. **100% Software 3D DDA Raycaster:**
   - No WebGL or external 3D library; every pixel at `320x200` is raycasted in Blood.
   - Procedural `16x16` textures for 12 block types (`Air`, `Grass`, `Dirt`, `Stone`, `Sand`, `Wood`, `Leaves`, `Water`, `Cobble`, `Torch`, `Snow`, `Glass`).
   - Day/night cycle (~3000 ticks per full day), distance fog, face shading, and 3x3x3 torch light boost.
3. **Physics, Interaction & Audio:**
   - Per-axis AABB collision against solid blocks, water buoyancy/swimming, and fly mode.
   - Block breaking (with 3D particle bursts) and block placement (preventing self-trapping).
   - Synthesized stereo SFX: footsteps, jump, splash, block break, block place.
4. **World Persistence:**
   - Save and load directly in browser `localStorage` or export/import `.bcworld` binary files (`px, py, pz, yaw, pitch, day_time` + `world`).

## Controls (Browser)

| Input | Action |
| :--- | :--- |
| Click canvas | Capture mouse (Pointer Lock) & start WebAudio |
| `W A S D` | Move / strafe |
| `Mouse` | Look around |
| `Left Click` | Break targeted block |
| `Right Click` | Place selected block |
| `Space` | Jump / Swim up / Fly up |
| `Shift` | Sneak / Fly down |
| `R` | Sprint |
| `F` | Toggle Fly mode |
| `T` | Fast-forward day/night cycle |
| `1` - `9` / `Scroll` | Select hotbar slot |

## Build, Test & Run

### Prerequisites
- [Blood](https://github.com/anomalyco/blood) `0.0.23` (`blood` in `PATH`)
- `clang` (16+) and `wasm-ld`
- `node` (for `build.sh` offset injection and `serve.js`)

### Commands

```bash
# 1. Type and borrow check
blood check

# 2. Run unit tests and std.Tape property/fuzz tests
blood test

# 3. Run statistical benchmarks (-O3)
blood bench

# 4. Build bloodcraft.wasm + libbloodcraft.a + bloodcraft_native
./build.sh

# 5. Serve the WebAssembly build
PORT=9121 node serve.js
# Open http://localhost:9121/

# 6. Native benchmark, raw video dump, and scripted gameplay video
./bloodcraft_native --bench 60
./bloodcraft_native --dump preview.raw 35
clang -O3 bot_gameplay.c libbloodcraft.a -o bot_gameplay -lpthread -lm
./bot_gameplay gameplay.rgb gameplay.aud
```

See [`bloodcraft_gameplay.mp4`](bloodcraft_gameplay.mp4) for a 15-second 35 FPS capture (with synthesized stereo audio) recorded directly from `bot_gameplay`.

## Measured Performance

Measured on Oracle Cloud ARM64 (`2 OCPU`, `12 GB RAM`):
- **WASM binary size:** `24,402` bytes (`bloodcraft.wasm`)
- **`blood bench` (`bench_render_frame`):** `12.67 ms/iter` median (~79 FPS), `2.2 MiB` peak RSS
- **`blood bench` (`bench_world_gen`):** `2.03 ms/iter` median, `2.0 MiB` peak RSS
- **Native runner (`./bloodcraft_native --bench 60`):** `15.33 ms/tick` (~65 FPS)
- **Tests (`blood test`):** `8 passed, 0 failed` (including `std.Tape` fuzzing on `world_idx` and `step_physics`)
