# Build & Bring-Up Guide (`r6v-nx`)

## Prerequisites

1. **Host tools (for ReXGlue v0.10.0 codegen & shader pipeline):**
   - `clang` / `clang++` 19 or newer (`std::expected`)
   - `cmake` >= 3.25, `ninja`, `python3` >= 3.10, `git`
   - Vulkan SDK (`dxc` and `spirv-val`) for building `r6v_shaders.dslib`
2. **Nintendo Switch toolchain (devkitPro):**
   - Install devkitPro and run:
     ```bash
     sudo dkp-pacman -S switch-dev deko3d
     ```
   - Or build from source with `toolchain/build_devkita64.sh` and `toolchain/build_libnx.sh`.

## Step 1: Extract Your Retail Disc

```bash
python3 r6v/tools/stage_sd.py "path/to/Rainbow Six Vegas.iso" -o game
```

Copy the resulting `game/` directory to `sdmc:/switch/r6v-nx/game/` on your Switch SD card.

## Step 2: Recompile `default.xex` (ReXGlue v0.10.0)

```bash
REX_DUMP_SECTIONS=r6v/out/sections r6v/tools/codegen.sh game/default.xex
```

### Populating Build-Specific Manifest Overrides

1. **Gap / leaf functions:**
   Use the `.text` section dump from `r6v/out/sections/` and its virtual base address from the ReXGlue log:
   ```bash
   python3 r6v/tools/find_gap_functions.py \
       r6v/recomp/generated/default \
       r6v/out/sections/.text.bin \
       0x82XXXXXX > r6v/recomp/r6v_leaf_functions.toml
   ```
2. **CRT `setjmp` / `longjmp`:**
   Locate `setjmp` and `longjmp` in your `default.xex` and uncomment `setjmp_address` / `longjmp_address` in
   `r6v/recomp/r6v_functions.toml`, then re-run `r6v/tools/codegen.sh game/default.xex`.

## Step 3: Build `r6v.nro`

```bash
r6v/tools/build_linux.sh
```

Once you locate the XDK `D3DDevice_CreateVertexShader` and `D3DDevice_CreatePixelShader` symbols in the
recompiled output, pass them to enable automatic shader dumping and address-based shader matching:

```bash
R6V_HOOK_CREATE_VERTEX_SHADER=sub_82XXXXXX \
R6V_HOOK_CREATE_PIXEL_SHADER=sub_82YYYYYY \
RECONFIGURE=1 r6v/tools/build_linux.sh
```

Copy `r6v/out/sw/r6v.nro` to `sdmc:/switch/r6v-nx/r6v-nx.nro`. Launch via Title Takeover (hold `R` while
opening a title; applet mode does not provide enough memory).

## Step 4: Build the Shader Library (`r6v_shaders.dslib`)

After the first boot dumps shader containers to `sdmc:/switch/r6v-nx/shaders_dump/`, copy `shaders_dump/` back
to your PC and run:

```bash
VULKAN_BIN=/path/to/vulkan/bin shaders/build_library.sh shaders_dump r6v/out/shaders
```

Copy `r6v/out/shaders/r6v_shaders.dslib` (and `shadercache_dksh.bin` if built with `DKSH=1`) next to `r6v-nx.nro`.
