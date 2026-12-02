// r6v - collects the game's shaders as it creates them, for the shader library.
//
// The deko3d renderer draws with shaders translated ahead of time (XenosRecomp -> HLSL -> SPIR-V), found by
// a fingerprint of each shader's container. Wrapping the XDK's D3DDevice_CreateVertexShader and
// D3DDevice_CreatePixelShader catches every shader container in guest memory (r3 = pFunction), regardless
// of how Unreal Engine 3 packages/compresses them on disc.
//
// Because guest virtual addresses are build-specific, the two hook wrappers are gated behind CMake cache
// variables R6V_HOOK_CREATE_VERTEX_SHADER and R6V_HOOK_CREATE_PIXEL_SHADER (e.g. sub_82XXXXXX). Once you
// locate those two XDK functions in your recompiled default.xex, pass them to CMake (or env vars in
// r6v/tools/build_linux.sh) to activate shader dumping and address-based library lookup.

#include "r6v_pch.h"

#include "r6v_shaders.h"

#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>

#include <xxhash.h>

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_set>

REXCVAR_DEFINE_BOOL(r6v_shader_dump, false, "R6V",
                    "Write every shader container the game creates to shaders_dump/ next to the executable.");

namespace {

std::mutex g_mutex;
std::unordered_set<uint64_t> g_seen;
std::filesystem::path g_dir;
std::atomic<uint32_t> g_written{0};
std::atomic<uint32_t> g_rejected{0};

[[maybe_unused]] void Dump(uint8_t* base, uint32_t address, const char* stage, bool missing) {
  const bool dump_missing = missing && r6v::shaders::Global().cargada();
  if (!address || !(dump_missing || REXCVAR_GET(r6v_shader_dump))) return;
  const uint32_t flags = REX_LOAD_U32(address);
  const uint32_t virtual_size = REX_LOAD_U32(address + 4);
  const uint32_t physical_size = REX_LOAD_U32(address + 8);
  const uint64_t size = uint64_t(virtual_size) + physical_size;
  if ((flags & 0xFFFF0000u) != 0x102A0000u || size < 36 || size > (4u << 20)) {
    if (g_rejected.fetch_add(1) < 8) {
      REXLOG_WARN("[shaders] {} at {:08X}: not a shader container (flags {:08X}, size {})", stage, address,
                  flags, size);
    }
    return;
  }
  const uint8_t* data = REX_RAW_ADDR(address);
  const uint64_t hash = XXH3_64bits(data, size);

  std::lock_guard<std::mutex> lock(g_mutex);
  if (!g_seen.insert(hash).second) return;
  if (g_dir.empty()) {
    g_dir = rex::filesystem::GetExecutableFolder() / "shaders_dump";
    std::error_code ec;
    std::filesystem::create_directories(g_dir, ec);
  }
  char name[64];
  std::snprintf(name, sizeof(name), "%s_%016llx.bin", stage, static_cast<unsigned long long>(hash));
  const auto path = g_dir / name;
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) return;
  if (FILE* f = std::fopen(path.string().c_str(), "wb")) {
    std::fwrite(data, 1, size_t(size), f);
    std::fclose(f);
    const uint32_t n = g_written.fetch_add(1) + 1;
    if (missing && r6v::shaders::Global().cargada()) {
      REXLOG_WARN("[shaders] {} not in the library: written to shaders_dump/{} ({} bytes)", stage, name, size);
    } else if (n <= 4 || n % 100 == 0) {
      REXLOG_INFO("[shaders] {} new containers written (last: {} {} bytes, flags {:08X})", n, name, size, flags);
    }
  }
}

[[maybe_unused]] const rex::x360::EntradaShader* Entrada(uint8_t* base, uint32_t address) {
  auto& biblioteca = r6v::shaders::Global();
  if (!address || !biblioteca.cargada()) return nullptr;
  const uint32_t flags = REX_LOAD_U32(address);
  const uint64_t size = uint64_t(REX_LOAD_U32(address + 4)) + REX_LOAD_U32(address + 8);
  if ((flags & 0xFFFF0000u) != 0x102A0000u || size < 36 || size > (4u << 20)) return nullptr;
  return biblioteca.PorContenedor({REX_RAW_ADDR(address), size_t(size)});
}

[[maybe_unused]] void Registrar(PPCContext& ctx, uint32_t container, const rex::x360::EntradaShader* entrada) {
  auto& biblioteca = r6v::shaders::Global();
  if (container && biblioteca.cargada()) {
    biblioteca.RegistrarObjeto(rex::system::kernel_memory(), ctx.r3.u32, entrada);
  }
}

}  // namespace

#define R6V_CAT_IMPL(a, b) a##b
#define R6V_CAT(a, b) R6V_CAT_IMPL(a, b)

#if defined(R6V_HOOK_CREATE_VERTEX_SHADER)
REX_EXTERN(R6V_CAT(__imp__, R6V_HOOK_CREATE_VERTEX_SHADER));
REX_EXTERN(R6V_HOOK_CREATE_VERTEX_SHADER) {
  const uint32_t container = ctx.r3.u32;
  const rex::x360::EntradaShader* entrada = Entrada(base, container);
  Dump(base, container, "vs", !entrada);
  R6V_CAT(__imp__, R6V_HOOK_CREATE_VERTEX_SHADER)(ctx, base);
  Registrar(ctx, container, entrada);
}
#endif

#if defined(R6V_HOOK_CREATE_PIXEL_SHADER)
REX_EXTERN(R6V_CAT(__imp__, R6V_HOOK_CREATE_PIXEL_SHADER));
REX_EXTERN(R6V_HOOK_CREATE_PIXEL_SHADER) {
  const uint32_t container = ctx.r3.u32;
  const rex::x360::EntradaShader* entrada = Entrada(base, container);
  Dump(base, container, "ps", !entrada);
  R6V_CAT(__imp__, R6V_HOOK_CREATE_PIXEL_SHADER)(ctx, base);
  Registrar(ctx, container, entrada);
}
#endif
