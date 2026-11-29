// r6v - the recompiled code's "interrupts off" regions and startup system banner.

#include "r6v_pch.h"

#include <rex/cvar.h>
#include <rex/logging.h>

#include "r6v_cpu.h"

#if defined(__SWITCH__)
#include <switch.h>
#endif

REXCVAR_DECLARE(bool, switch_atajos_depuracion);  // the SDK's ZL + ZR shortcuts

REXCVAR_DEFINE_BOOL(r6v_msr_cerrojo_global, false, "R6V",
                    "mtmsrd regions of the recompiled code as one process-wide mutex, as the codegen makes them. "
                    "false = per-thread state (the atomics are already compare-and-swap)");

namespace r6v::cpu {

void Configurar() {
#if !R6V_DEPURACION
  if (REXCVAR_GET(switch_atajos_depuracion)) {
    REXCVAR_SET(switch_atajos_depuracion, false);
    REXLOG_INFO("[cpu] switch_atajos_depuracion ignored: release build (FPS counter only)");
  }
#endif
  ppc_msr_cerrojo_global_() = REXCVAR_GET(r6v_msr_cerrojo_global);
  REXLOG_INFO("[cpu] mtmsrd regions: {}", ppc_msr_cerrojo_global_() ? "global mutex (codegen)" : "per thread");
}

void InformarSistema() {
#if defined(__SWITCH__)
  const u32 hos = hosversionGet();
  const bool aplicacion = appletGetAppletType() == AppletType_Application;
  REXLOG_INFO("r6v-nx {} (commit {}), firmware {}.{}.{}{}, {}, {}", R6V_VERSION, R6V_COMMIT, HOSVER_MAJOR(hos),
              HOSVER_MINOR(hos), HOSVER_MICRO(hos), hosversionIsAtmosphere() ? " (Atmosphere)" : "",
              aplicacion ? "title takeover" : "APPLET MODE",
              appletGetOperationMode() == AppletOperationMode_Handheld ? "handheld" : "docked");
  if (!aplicacion) {
    REXLOG_WARN("r6v-nx: started as an applet (from the album?): not enough memory. Start any game while "
                "holding R and open the Homebrew Menu from there");
  }
#else
  REXLOG_INFO("r6v-nx {} (commit {})", R6V_VERSION, R6V_COMMIT);
#endif
}

}  // namespace r6v::cpu

// The PCH declares the check hook of patch_local_regs.py; that pass is off in this port by default.
extern "C" void r6v_regcheck_fail(const char*, const char*, int, const char*, const uint64_t*, const PPCContext*) {}
