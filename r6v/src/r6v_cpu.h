// r6v - the recompiled code's "interrupts off" regions and startup system banner (r6v_cpu.cpp).

#pragma once

namespace r6v::cpu {

// Before the game's first thread runs: reads r6v_msr_cerrojo_global.
void Configurar();

// Logs the build (version, commit) and Switch console state (firmware, Atmosphere, title takeover/applet,
// handheld/docked) at the top of the log.
void InformarSistema();

}  // namespace r6v::cpu
