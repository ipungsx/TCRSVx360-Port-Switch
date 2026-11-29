#!/usr/bin/env python3
"""Make the Switch PCH for Rainbow Six: Vegas's recompiled tree.

Patches the generated r6v_pch.h for devkitA64 (GCC) and Nintendo Switch:
  1. DEFINE_REX_FUNC gets a GCC branch (attributes after the declarator), otherwise GCC
     drops the weak alias and linking fails with undefined sub_ symbols.
  2. REX_RAW_ADDR_W(x, n) falls back to REX_RAW_ADDR(x).
  3. Per-thread mtmsrd interrupt-lock depth (switchable back to global mutex via cvar).
  4. Declares r6v_regcheck_fail for optional local-register verification builds.

Usage: make_nx_pch.py <generated/default/r6v_pch.h> <out.h>
"""
import sys

src, dst = sys.argv[1], sys.argv[2]
text = open(src, encoding="utf-8").read()

GCC_BRANCH = '''#elif defined(__GNUC__) && !defined(__clang__)
// GCC (devkitA64): attributes go after the declarator, or the weak alias is dropped.
#define DEFINE_REX_FUNC(name)                                       \\
  extern "C" REX_FUNC(name)                                         \\
      __attribute__((alias("__imp__" #name), weak, noinline));      \\
  REX_EXTERN(__imp__##name)
#else
#define DEFINE_REX_FUNC(name)                                       \\
  __attribute__((alias("__imp__" #name)))'''

anchor = '''#else
#define DEFINE_REX_FUNC(name)                                       \\
  __attribute__((alias("__imp__" #name)))'''
if text.count(anchor) != 1:
    sys.exit("DEFINE_REX_FUNC anchor not found exactly once")
text = text.replace(anchor, GCC_BRANCH)

if "REX_RAW_ADDR_W" not in text:
    text = text.rstrip() + '''

//=============================================================================
// Switch (rexglue-sdk-nx): compatibility store address macro.
//=============================================================================
#ifndef REX_RAW_ADDR_W
#define REX_RAW_ADDR_W(x, n) REX_RAW_ADDR(x)
#endif
'''

OLD_LOCKS_START = "#define REX_CHECK_GLOBAL_LOCK()"
OLD_LOCKS_END = "rex::thread::global_critical_region::mutex().unlock();                                \\\n  } while (0)\n"
i = text.find(OLD_LOCKS_START)
j = text.find(OLD_LOCKS_END, i)
if i < 0 or j < 0 or text.count(OLD_LOCKS_START) != 1:
    sys.exit("interrupt lock macros not found exactly once")
j += len(OLD_LOCKS_END)
NEW_LOCKS = """// Switch (make_nx_pch.py): per-thread interrupt lock state unless ppc_msr_cerrojo_global_().
inline bool& ppc_msr_cerrojo_global_() {
  static bool global = false;
  return global;
}

inline i32& ppc_msr_profundidad_() {
  static thread_local i32 profundidad = 0;
  return profundidad;
}

#define REX_CHECK_GLOBAL_LOCK()                                          \\
  (ppc_msr_cerrojo_global_() ? ([&]() -> u64 {                           \\
    auto lock_ = rex::thread::global_critical_region::AcquireDirect();   \\
    return ppc_global_lock_count_().load() ? 0 : 0x8000;                 \\
  }())                                                                   \\
                             : (ppc_msr_profundidad_() ? u64(0) : u64(0x8000)))

#define REX_ENTER_GLOBAL_LOCK()                              \\
  do {                                                       \\
    if (ppc_msr_cerrojo_global_()) {                         \\
      rex::thread::global_critical_region::mutex().lock();   \\
      ppc_global_lock_count_().fetch_add(1);                 \\
    } else {                                                 \\
      ++ppc_msr_profundidad_();                              \\
    }                                                        \\
  } while (0)

#define REX_LEAVE_GLOBAL_LOCK()                              \\
  do {                                                       \\
    if (ppc_msr_cerrojo_global_()) {                         \\
      ppc_global_lock_count_().fetch_sub(1);                 \\
      rex::thread::global_critical_region::mutex().unlock(); \\
    } else {                                                 \\
      --ppc_msr_profundidad_();                              \\
    }                                                        \\
  } while (0)
"""
text = text[:i] + NEW_LOCKS + text[j:]

if "r6v_regcheck_fail" not in text:
    text = text.rstrip() + '''

//=============================================================================
// Switch (make_nx_pch.py): check hook for optional local-register verification.
//=============================================================================
extern "C" void r6v_regcheck_fail(const char* function, const char* callee, int site, const char* regs,
                                  const uint64_t* before, const PPCContext* ctx);
'''

try:
    previous = open(dst, encoding="utf-8").read()
except OSError:
    previous = None
if previous == text:
    print("unchanged", dst)
else:
    open(dst, "w", encoding="utf-8").write(text)
    print("wrote", dst)
