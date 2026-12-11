// r6v - Tom Clancy's Rainbow Six: Vegas (Xbox 360) on the Nintendo Switch.
//
// Where the game lives, next to the NRO (sdmc:/switch/r6v-nx/ on the console):
//   game/     the extracted retail Xbox 360 disc containing default.xex and game assets
//             (r6v/tools/stage_sd.py extracts it from your ISO)

#pragma once

#include "r6v_menu.h"
#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/logging.h>
#include <rex/rex_app.h>
#include <rex/runtime.h>
#include <rex/system.h>
#include <rex/ui/overlay/achievement_notification.h>

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>

#include "r6v_cpu.h"
#if R6V_DEKO3D
#include "r6v_gpu.h"
#endif

#if defined(__SWITCH__)
#include <rex/ui/switch_apm.h>
#endif

// Handheld GPU clock through Horizon's own performance profiles (not an overclock).
REXCVAR_DEFINE_INT32(r6v_gpu_portatil_mhz, 0, "R6V",
                     "GPU in handheld mode through Horizon's performance profiles: 460 or 384 MHz; 0 = leave it "
                     "(307.2 MHz stock)")
    .range(0, 460);

REXCVAR_DEFINE_STRING(r6v_game_dir, "", "R6V", "Extracted disc folder. Empty: game/ next to the executable.");

class R6vApp : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<R6vApp>(new R6vApp(ctx, "r6v", PPCImageConfig));
  }

 protected:
#if R6V_DEKO3D
  // No Xenos emulation plugin in the deko3d build: r6v_gpu.cpp answers the game's Direct3D and reads its ring.
  void OnPreSetup(rex::RuntimeConfig& config) override {
    if (!config.graphics) config.graphics = r6v::gpu::CreateGraphicsSystem();
  }
#endif

  // game_data_root is the folder with default.xex: game/ next to the NRO (or r6v_game_dir).
  void OnConfigurePaths(rex::PathConfig& paths) override {
    if (!paths.game_data_root.empty()) return;
    std::error_code ec;
    if (const std::string flag = REXCVAR_GET(r6v_game_dir); !flag.empty()) {
      paths.game_data_root = flag;
      return;
    }
    const auto folder = rex::filesystem::GetExecutableFolder();
    if (!folder.empty()) {
      for (const auto& candidate : {folder / "game", folder / "disc1", folder}) {
        if (std::filesystem::is_regular_file(candidate / "default.xex", ec)) {
          paths.game_data_root = candidate;
          return;
        }
      }
    }
#if defined(__SWITCH__)
    for (const auto& candidate : {std::filesystem::path("sdmc:/switch/r6v-nx/game"),
                                  std::filesystem::path("sdmc:/switch/r6v/game")}) {
      if (std::filesystem::is_regular_file(candidate / "default.xex", ec)) {
        paths.game_data_root = candidate;
        return;
      }
    }
#endif
  }

  void OnPostInitLogging() override {
    r6v::cpu::InformarSistema();
    r6v::menu::CargarOpciones();  // the options menu's saved choices, over r6v.toml (before cvars are final)
    DefaultFlag("input_vibracion", "true");
    DefaultFlag("input_vibracion_fuerza", "0.5");
#if !R6V_DEKO3D
    DefaultFlag("gpu_plugin", "xenos");
#endif
  }

  void OnLoadXexImage(std::string& xex_image) override {
    std::error_code ec;
    const auto root = game_data_root();
    if (!std::filesystem::is_regular_file(root / "default.xex", ec)) {
      Fail(std::string("r6v: default.xex is missing from ") + root.string() +
           " (extract your disc with r6v/tools/stage_sd.py)");
    }
    REXLOG_INFO("r6v: disc at {}; loading {}", root.string(), xex_image);
  }

  void OnPreLaunchModule() override {
    r6v::cpu::Configurar();
    r6v::menu::Instalar();
#if R6V_DEKO3D
    // Single-tile 1x rendering mode: switch Ubisoft's active tiling mode pointer (0x8363EE4C) from Entry 1
    // (0x8363E204: 1280x720 2xMSAA Horizontal Split, 2 tiles) to built-in Entry 0 (0x8363DFF8: 1280x720 No MSAA,
    // 1 tile). deko3d already renders at 1x, so visuals stay identical while UE3 CPU + GPU ring work drop in half.
    if (auto* mem = runtime() ? runtime()->memory() : nullptr) {
      constexpr uint32_t kTilingPtrAddr = 0x8363EE4Cu;
      constexpr uint32_t kEntry1Be = 0x04E26383u;  // 0x8363E204 big-endian
      constexpr uint32_t kEntry0Be = 0xF8DF6383u;  // 0x8363DFF8 big-endian
      if (auto* slot = mem->TranslateVirtual<uint32_t*>(kTilingPtrAddr); slot && *slot == kEntry1Be) {
        *slot = kEntry0Be;
        REXLOG_INFO("r6v: tiling mode 0x8363EE4C switched to Entry 0 (1280x720 No MSAA, 1 tile)");
      }
    }
#endif
#if defined(__SWITCH__)
    if (const int32_t mhz = REXCVAR_GET(r6v_gpu_portatil_mhz); mhz > 0) {
      RexSwitchApmPedirGpuMhz(mhz);
      RexSwitchApmAplicar();
    }
#endif
  }

  // No achievement toast: on the Switch it moves presentation to the UI thread.
  std::unique_ptr<rex::ui::AchievementNotificationDialog> CreateAchievementNotificationDialog() override {
    return nullptr;
  }

 private:
  static void DefaultFlag(const char* name, const char* value) {
    if (!rex::cvar::GetFlagInfo(name) || rex::cvar::GetFlagSource(name) != rex::cvar::Source::kDefault) return;
    rex::cvar::SetFlagByName(name, value);
  }

  [[noreturn]] static void Fail(const std::string& msg) {
    REXLOG_ERROR("{}", msg);
    rex::ShowSimpleMessageBox(rex::SimpleMessageBoxType::Error, msg);
    rex::FlushLogging();
    std::_Exit(1);
  }
};
