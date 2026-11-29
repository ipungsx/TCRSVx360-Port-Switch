# r6v-nx

Tom Clancy's Rainbow Six: Vegas (Xbox 360) Nintendo Switch port scaffolding as a homebrew NRO, modelled on
[condemnedCOx360-Port-Switch](https://github.com/ipungsx/condemnedCOx360-Port-Switch) and
[ds2-nx](https://github.com/VasilkovND/ds2-nx). The game's PowerPC code is statically recompiled to C++ with
[ReXGlue](https://github.com/rexglue/rexglue-sdk) v0.10.0 and built for the Switch on
[rexglue-sdk-nx](https://github.com/nx-mod/rexglue-sdk-nx) with a deko3d renderer.

> [!NOTE]
> You need your own copy of the game (the retail Xbox 360 disc). This repository contains no game data and no
> game code: the recompiled C++ is generated locally on your machine from your `default.xex`.

**Status: 0.1.0 (bring-up scaffolding).** Build system, Switch toolchain integration, ReXGlue manifest templates,
deko3d graphics system, shader pipeline, and options overlay (`ZL + ZR + Minus`) are wired up. Build-specific
guest addresses (`setjmp`/`longjmp`, `D3DDevice_CreateVertexShader`/`D3DDevice_CreatePixelShader`, and gap
functions) must be populated from your retail `default.xex` during bring-up — see [INSTALL.md](INSTALL.md).

## Layout

| Folder | Contents |
|---|---|
| `r6v/` | The game project: CMake, Switch glue (`src/`), codegen manifest (`recomp/`), scripts (`tools/`), SDK patches |
| `shaders/` | Shader toolchain: Xenos microcode -> HLSL -> SPIR-V -> `r6v_shaders.dslib` and DKSH cache |
| `sdk/` | **Submodule** -> `rexglue-sdk-nx` (`switch` branch, pinned at `f961303`) |
| `toolchain/` | `build_devkita64.sh` and `build_libnx.sh`: build devkitA64/libnx from GitHub sources |
| `tools/switch/cmake/` | `switch-devkitA64.cmake`, the CMake cross-compilation toolchain file |

## Build

See [INSTALL.md](INSTALL.md). In short:

```bash
python3 r6v/tools/stage_sd.py "Rainbow Six Vegas.iso" -o game   # extract your disc
r6v/tools/codegen.sh game/default.xex                           # recompile default.xex (host clang >= 19)
r6v/tools/build_linux.sh                                        # -> r6v/out/sw/r6v.nro
```

## Legal

Unofficial fan port with no affiliation to Ubisoft or Red Storm Entertainment. You provide your own legally
obtained copy of the game. No game assets or prebuilt NRO files are distributed in this repository.

Source code is under the GPL-3.0 license (see [LICENSE](LICENSE)). SDK changes are under the SDK's BSD-3-Clause
license, and shader translator changes are under MIT. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
