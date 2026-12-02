# r6v-nx

**Tom Clancy's Rainbow Six: Vegas** (Xbox 360) static recompilation port to **Nintendo Switch** (`.nro`), modelled on [condemnedCOx360-Port-Switch](https://github.com/ipungsx/condemnedCOx360-Port-Switch) and [ds2-nx](https://github.com/VasilkovND/ds2-nx).

The retail Xbox 360 PowerPC executable (`default.xex`) is statically recompiled to C++ using [ReXGlue](https://github.com/rexglue/rexglue-sdk) v0.10.0 and built for Nintendo Switch on [rexglue-sdk-nx](https://github.com/nx-mod/rexglue-sdk-nx) with a native **deko3d** GPU backend and an offline Xenos-to-SPIR-V / Tegra X1 DKSH shader pipeline.

> [!IMPORTANT]
> **Bring your own game:** You must provide your own legally obtained copy of the retail Xbox 360 disc (`game/`).
> No copyrighted game data (`default.xex`, maps, textures, audio) is included in this repository.

---

## Current Status (`v0.1.0`)

| Milestone | Status | Notes |
|---|---|---|
| **Static Recompilation (`default.xex`)** | Complete | **0 analysis errors** across `279` generated C++ units; all `setjmp`/`longjmp`, vtable leaf, and switch-table functions registered. |
| **Intro Videos (Bink)** | Working | Ubisoft & Unreal Technology Bink intros render cleanly (Bink VS similarity tie-breaker + omitted SPIR-V samplers fixed). |
| **Title Screen & Menus** | Working | Full navigation, difficulty selection, and audio playback. |
| **Mission 1 Loading** | Working | UE3 `0x0000CE01` virtual `KMemoryBlock` exhaustion fixed (`0026-virtual-commit-granule.patch`). |
| **Mission 1 3D FPS Gameplay** | Verified (Recomp) | Verified end-to-end from boot through Blackhawk helicopter ride, free-look, fast-rope descent, and playable FPS movement in *San Joshua del Mosquiera, Mexico* (0 crashes / 0 unresolved calls on the native Linux x86\_64 + Vulkan build of the recompiled game). |
| **Switch Shader Pipeline (`uam 1.1.0`)** | Verified | `1,433` UE3 shaders packed in `r6v_shaders.dslib` (**0 missing shaders** across 598 live Mission 1 runtime shaders); **4,163 / 4,163** Tegra X1 DKSH shader variants compiled with **0 failures**. |
| **Nintendo Switch Hardware (`deko3d`)** | In Testing | ARM64 `r6v.nro` builds cleanly and passes startup smoke tests; full on-console gameplay performance profiling is ongoing. |

---

## Supported Retail Build

The pre-populated guest addresses in [`r6v/recomp/r6v_functions.toml`](r6v/recomp/r6v_functions.toml) and [`r6v/recomp/r6v_leaf_functions.toml`](r6v/recomp/r6v_leaf_functions.toml) target the retail Xbox 360 disc build:

- **Title ID:** `555307D6`
- **Media ID:** `5CB271BD`
- **Version:** `0.0.0.1` (`2006-11-05`)
- **`default.xex` SHA-256:** `ded7a3844267eb7790e90e0dea7bb4623418c9d9fdc7ace5dcb25f4fe6ad9eea`

---

## Key Technical Highlights

- **CFG-Aware Function Recovery (`r6v/tools/find_gap_functions.py`):** Recovers leaf vtable methods, callbacks, and inline `bctr` jump-table functions omitted from `.pdata` (including the 7 multi-block/switch-table functions such as `0x82D36BC8` required for Mission 1 gameplay entry).
- **UE3 Virtual Memory Support (`r6v/sdk-patches/0026-virtual-commit-granule.patch`):** Resolves `0x0000CE01` virtual memory commit exhaustion during large Unreal Engine 3 level loads.
- **Offline UE3 Shader Pipeline (`r6v/tools/extract_shaders.py`, `shaders/`):**
  - Extracts Xbox 360 Xenos shader containers directly from UE3 `*.shaders` and `*.lin` packages.
  - Extends XenosRecomp with `tfetch1D` support, default `SQ_LOOP_CONST` (`i0..i31`) declarations, and automatic synthesis of constant-table samplers/bools missing from UE3 shader headers.
  - Translates Xenos microcode → HLSL → SPIR-V (`r6v_shaders.dslib`) and optionally precompiles Tegra X1 native GPU shaders (`shadercache_dksh.bin`) via `uam 1.1.0` to minimize in-game shader compilation stutter.
- **Switch Integration (`r6v/src/`):**
  - Direct NRO launch support with null `argv[0]` guard and SD card `game/` path fallback.
  - Xbox 360 import stubs (`XUsbcamGetState`, `DMSDK_xbox360`, `dmdcp_xbox360`).
  - In-game options & profiling overlay (`ZL + ZR + Minus`).

---

## Repository Layout

| Path | Description |
|---|---|
| `r6v/src/` | Switch entry point, shader library loader (`r6v_shaders.cpp`), graphics/input glue, and Xbox 360 import stubs |
| `r6v/recomp/` | ReXGlue manifest (`r6v_config.toml`), manual function overrides (`r6v_functions.toml`), and recovered leaf functions (`r6v_leaf_functions.toml`) |
| `r6v/tools/` | Build & helper scripts: `stage_sd.py`, `codegen.sh`, `build_linux.sh`, `find_gap_functions.py`, `extract_shaders.py`, `prepare_tree.py` |
| `r6v/sdk-patches/` | 26 ordered patches applied to `rexglue-sdk-nx` (deko3d formats, virtual commit granule, occlusion queries, overlay, etc.) |
| `shaders/` | Offline Xenos → HLSL → SPIR-V (`ds_hlsl`, `ds_empaquetar`) and Tegra X1 DKSH (`ds_dksh`) compiler pipeline |
| `sdk/` | Git submodule pointing to `rexglue-sdk-nx` (`switch` branch, pinned at `f961303`) |
| `toolchain/` | Helper scripts (`build_devkita64.sh`, `build_libnx.sh`) to build devkitA64 / libnx from source |
| `tools/switch/cmake/` | CMake cross-compilation toolchain file (`switch-devkitA64.cmake`) |

---

## Building from Source

See [INSTALL.md](INSTALL.md) for detailed prerequisites and troubleshooting.

### Prerequisites
- **Host toolchain:** `clang` / `clang++` >= 19, `cmake` >= 3.25, `ninja`, `python3` >= 3.10, `git`
- **Switch toolchain:** devkitPro (`switch-dev`, `deko3d`) or built via `toolchain/`
- **Shader toolchain:** Vulkan SDK (`dxc`, `spirv-val`)

### Quick Build Steps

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

## Nintendo Switch Installation

1. Download `r6v.nro`, `r6v_shaders.dslib`, and `shadercache_dksh.bin` from the [Releases](https://github.com/ipungsx/TCRSVPortSWitch/releases) page (or build them yourself using the steps above).
2. Extract your own retail Xbox 360 disc into a `game/` folder (using `python3 r6v/tools/stage_sd.py "Rainbow Six Vegas.iso" -o game` or any Xbox 360 ISO extractor).
3. Copy everything to your Switch SD card:

```text
sdmc:/switch/r6v-nx/
├── r6v.nro
├── r6v_shaders.dslib
├── shadercache_dksh.bin   # precompiled Tegra X1 DKSH cache (recommended)
└── game/
    ├── default.xex
    ├── KellerGame/
    └── ...
```

- **Launch via Title Override:** Hold `R` while launching an installed Switch title to open the Homebrew Menu with full RAM access. **Applet Mode (Album) does not have enough memory.**
- **Options Overlay:** Press `ZL + ZR + Minus` in-game to toggle the options & diagnostics overlay.

---

## Legal & Licensing

Unofficial fan port with no affiliation with Ubisoft or Red Storm Entertainment. You must supply your own legally obtained copy of the game (`game/`). No game assets (`default.xex`, maps, textures, audio) are distributed in this repository.

- Project source code: **GPL-3.0** (see [LICENSE](LICENSE))
- `rexglue-sdk-nx` patches: **BSD-3-Clause**
- Shader translator changes: **MIT**
- Full attributions: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
