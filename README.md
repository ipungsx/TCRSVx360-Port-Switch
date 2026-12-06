# r6v-nx

Nintendo Switch port of **Tom Clancy's Rainbow Six: Vegas** (Xbox 360) via static recompilation, based on [condemnedCOx360-Port-Switch](https://github.com/ipungsx/condemnedCOx360-Port-Switch) and [ds2-nx](https://github.com/VasilkovND/ds2-nx).

The retail Xbox 360 PowerPC executable (`default.xex`) is statically recompiled to C++ with [ReXGlue](https://github.com/rexglue/rexglue-sdk) v0.10.0 and built for Switch on [rexglue-sdk-nx](https://github.com/nx-mod/rexglue-sdk-nx) using the native **deko3d** GPU backend and an offline Xenos-to-SPIR-V / Tegra X1 DKSH shader pipeline.

> [!IMPORTANT]
> **Bring your own game:** You must provide your own legally obtained copy of the retail Xbox 360 disc (`game/`). No copyrighted game data (`default.xex`, maps, textures, audio) is included in this repository or its releases.

---

## Current Status (`v0.1.1`)

| Area | Status | Notes |
|---|---|---|
| Static Recompilation (`default.xex`) | Working | 279 generated C++ units with 0 analysis errors; `setjmp`/`longjmp`, leaf vtable methods, and `bctr` switch tables recovered. |
| Intro Videos & Menus | Working | Ubisoft / Unreal Technology Bink intros, title screen, menus, and audio playback. |
| Mission 1 Gameplay (`deko3d` on Switch) | Playable | Verified on Nintendo Switch hardware through helicopter intro, fast-rope, and street combat. Reversed-Z prepass, EDRAM aliasing, `k_2_10_10_10_FLOAT` HDR clamp, particle NaN/Inf sanitization, and predicated tiling all active. |
| Shaders (`r6v_shaders.dslib` + DKSH) | Working | 2,196 SPIR-V shaders (1,603 unique) compiled cleanly with native `LoopStart`/`LoopEnd` loop emission; 2,895 Tegra X1 DKSH variants precompiled with `uam 1.1.0`. |
| Graphics Settings & AMD FSR 1.0 | Working | In-game overlay (`ZL + ZR + Minus`) with internal resolution scaling (`720p` down to `360p`), 2-pass FSR 1.0 (EASU + RCAS), sharpness control, handheld GPU clock, and persistent `r6v_opciones.toml`. |

---

## Supported Retail Build

The guest addresses in [`r6v/recomp/r6v_functions.toml`](r6v/recomp/r6v_functions.toml) and [`r6v/recomp/r6v_leaf_functions.toml`](r6v/recomp/r6v_leaf_functions.toml) target this Xbox 360 disc build:

- **Title ID:** `555307D6`
- **Media ID:** `5CB271BD`
- **Version:** `0.0.0.1` (`2006-11-05`)
- **`default.xex` SHA-256:** `ded7a3844267eb7790e90e0dea7bb4623418c9d9fdc7ace5dcb25f4fe6ad9eea`

---

## In-Game Graphics Menu (`ZL + ZR + Minus`)

Press **`ZL + ZR + Minus`** at any time during gameplay to open the graphics overlay. Use **D-Pad / Left Stick** to adjust values, **A** to save to `r6v_opciones.toml` next to `r6v.nro`, and **B** to close.

| Option | Values | Applies |
|---|---|---|
| **Resolution** | `100% 720P`, `87% 630P`, `75% 540P`, `62% 450P`, `50% 360P` | Next start |
| **FSR 1.0 Upscaling** | `OFF`, `ON` (2-pass EASU + RCAS to 720p) | Immediate |
| **FSR Sharpness** | `0%`, `25%`, `50%`, `75%`, `100%` | Immediate |
| **GPU (Handheld)** | `307 MHz`, `384 MHz`, `460 MHz` *(Docked is always 768 MHz)* | Next start |
| **Texture Filtering** | `TRILINEAR`, `2x`, `4x`, `8x`, `16x` | Next start |
| **Anti-Aliasing** | `OFF`, `FXAA` *(when FSR 1.0 is off)* | Immediate |
| **Volumetric Light** | `OFF`, `ON` | Immediate |
| **Brightness / Gamma** | `-5..+5` / `0.80..1.20` | Immediate |
| **Vibration** | `OFF`, `25%`, `50%`, `75%`, `100%` | Immediate |
| **FPS Counter** | `OFF`, `ON` | Immediate |

> [!TIP]
> For smoother handheld performance without losing edge clarity, set **Resolution** to `75% 540P` (or `62% 450P`), enable **FSR 1.0 Upscaling**, press **A** to save, and restart the game. Every scale step is an exact divisor of the game's 384/336 predicated-tiling boundary so there are no tile seams.

---

## Nintendo Switch Installation

1. Download `r6v.nro`, `r6v_shaders.dslib`, and `shadercache_dksh.bin` from the [Releases](https://github.com/ipungsx/TCRSVPortSWitch/releases) page (or build from source below).
2. Extract your retail Xbox 360 disc into a `game/` folder (using `python3 r6v/tools/stage_sd.py "Rainbow Six Vegas.iso" -o game` or any Xbox 360 ISO extractor).
3. Copy the files to your Switch SD card:

```text
sdmc:/switch/r6v-nx/
├── r6v.nro
├── r6v_shaders.dslib
├── shadercache_dksh.bin   # precompiled Tegra X1 DKSH shader cache
├── r6v_opciones.toml      # created automatically when saving settings
└── game/
    ├── default.xex
    ├── KellerGame/
    └── ...
```

- **Launch via Title Override:** Hold `R` while launching an installed Switch title to open the Homebrew Menu with full RAM access. **Applet Mode (Album) does not have enough memory.**

---

## Repository Layout

| Path | Description |
|---|---|
| `r6v/src/` | Switch entry point, shader library loader (`r6v_shaders.cpp`), graphics/input glue, in-game graphics menu (`r6v_menu.cpp`), and Xbox 360 stubs |
| `r6v/recomp/` | ReXGlue config (`r6v_config.toml`), manual function overrides (`r6v_functions.toml`), and recovered leaf functions (`r6v_leaf_functions.toml`) |
| `r6v/tools/` | Build and extraction scripts (`stage_sd.py`, `codegen.sh`, `build_linux.sh`, `find_gap_functions.py`, `extract_shaders.py`, `prepare_tree.py`) |
| `r6v/sdk-patches/` | 32 ordered patches applied to `rexglue-sdk-nx` (deko3d formats, reversed-Z prepass, EDRAM aliasing, HDR resolve clamp, FSR 1.0, resolution scaling, virtual commit granule, overlay) |
| `shaders/` | Offline Xenos → HLSL → SPIR-V (`ds_hlsl`, `ds_empaquetar`) and Tegra X1 DKSH (`ds_dksh`) compiler pipeline |
| `sdk/` | Git submodule pointing to `rexglue-sdk-nx` (`switch` branch, pinned at `f961303`) |
| `toolchain/` | Scripts (`build_devkita64.sh`, `build_libnx.sh`) to build devkitA64 / libnx from source |
| `tools/switch/cmake/` | CMake cross-compilation toolchain file (`switch-devkitA64.cmake`) |

---

## Building from Source

See [INSTALL.md](INSTALL.md) for full prerequisites and troubleshooting.

- **Host:** `clang`/`clang++` >= 19, `cmake` >= 3.25, `ninja`, `python3` >= 3.10, `git`
- **Switch:** devkitPro (`switch-dev`, `deko3d`) or built via `toolchain/`
- **Shaders:** Vulkan SDK (`dxc`, `spirv-val`)

```bash
# 1. Clone with submodules
git clone --recursive https://github.com/ipungsx/TCRSVPortSWitch.git
cd TCRSVPortSWitch

# 2. Extract your retail Xbox 360 disc
python3 r6v/tools/stage_sd.py "path/to/Rainbow Six Vegas.iso" -o game

# 3. Recompile default.xex to C++ with ReXGlue v0.10.0
r6v/tools/codegen.sh game/default.xex

# 4. Cross-compile Nintendo Switch NRO -> r6v/out/sw/r6v.nro
r6v/tools/build_linux.sh

# 5. Extract & compile UE3 shaders -> r6v_shaders.dslib (+ optional Tegra X1 DKSH cache)
python3 r6v/tools/extract_shaders.py game -o r6v/out/shaders_raw
VULKAN_BIN=/path/to/vulkan/bin DKSH=1 shaders/build_library.sh r6v/out/shaders_raw r6v/out/shaders
```

---

## Legal & Licensing

Unofficial fan port with no affiliation with Ubisoft or Red Storm Entertainment. You must supply your own legally obtained copy of the game (`game/`). No copyrighted game assets are distributed in this repository.

- Project source code: **GPL-3.0** ([LICENSE](LICENSE))
- `rexglue-sdk-nx` patches: **BSD-3-Clause**
- Shader translator changes: **MIT**
- Third-party attributions: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
