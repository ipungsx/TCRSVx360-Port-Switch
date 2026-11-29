// r6v - stubs for Xbox 360-only peripheral/DLL imports not implemented in rexglue-sdk-nx:
//   1. XUsbcam* (Xbox Live Vision USB camera, used for optional face-mapping)
//   2. DMSDK_xbox360 / dmdcp_xbox360 import thunks (Digimask face-mapping SDK, 0x833ACF7C..0x833AD18C)

#include "r6v_pch.h"

#include <rex/logging.h>

#include <atomic>

namespace {

constexpr uint32_t kErrorDeviceNotConnected = 0x0000048Fu;  // ERROR_DEVICE_NOT_CONNECTED

void LogStubOnce(std::atomic<bool>& logged, const char* name) {
  if (!logged.exchange(true)) {
    REXLOG_WARN("[r6v] stubbed Xbox 360 import called: {}", name);
  }
}

}  // namespace

#define R6V_USBCAM_STUB(name, ret_val)      \
  REX_EXTERN(__imp__##name) {               \
    (void)base;                             \
    static std::atomic<bool> logged{false}; \
    LogStubOnce(logged, #name);             \
    ctx.r3.u64 = (ret_val);                 \
  }

// XUSBCAM_STATE_DISCONNECTED == 0; other XUsbcam* APIs return ERROR_DEVICE_NOT_CONNECTED.
R6V_USBCAM_STUB(XUsbcamCreate, kErrorDeviceNotConnected)
R6V_USBCAM_STUB(XUsbcamDestroy, 0u)
R6V_USBCAM_STUB(XUsbcamGetState, 0u)
R6V_USBCAM_STUB(XUsbcamGetConfig, kErrorDeviceNotConnected)
R6V_USBCAM_STUB(XUsbcamSetConfig, kErrorDeviceNotConnected)
R6V_USBCAM_STUB(XUsbcamSetView, kErrorDeviceNotConnected)
R6V_USBCAM_STUB(XUsbcamGetView, kErrorDeviceNotConnected)
R6V_USBCAM_STUB(XUsbcamSetCaptureMode, kErrorDeviceNotConnected)
R6V_USBCAM_STUB(XUsbcamReadFrame, kErrorDeviceNotConnected)

#undef R6V_USBCAM_STUB

// Unresolved DMSDK_xbox360 (27 ordinals) and dmdcp_xbox360 (7 ordinals) import thunks
// from retail default.xex (Title ID 555307D6, v0.0.0.1).
#define R6V_DMSDK_THUNK_STUB(addr)          \
  REX_EXTERN(sub_##addr) {                  \
    (void)base;                             \
    static std::atomic<bool> logged{false}; \
    LogStubOnce(logged, "DMSDK/dmdcp sub_" #addr); \
    ctx.r3.u64 = 0u;                        \
  }

R6V_DMSDK_THUNK_STUB(833ACF7C)
R6V_DMSDK_THUNK_STUB(833ACF8C)
R6V_DMSDK_THUNK_STUB(833ACF9C)
R6V_DMSDK_THUNK_STUB(833ACFAC)
R6V_DMSDK_THUNK_STUB(833ACFBC)
R6V_DMSDK_THUNK_STUB(833ACFCC)
R6V_DMSDK_THUNK_STUB(833ACFDC)
R6V_DMSDK_THUNK_STUB(833ACFEC)
R6V_DMSDK_THUNK_STUB(833ACFFC)
R6V_DMSDK_THUNK_STUB(833AD00C)
R6V_DMSDK_THUNK_STUB(833AD01C)
R6V_DMSDK_THUNK_STUB(833AD02C)
R6V_DMSDK_THUNK_STUB(833AD03C)
R6V_DMSDK_THUNK_STUB(833AD04C)
R6V_DMSDK_THUNK_STUB(833AD05C)
R6V_DMSDK_THUNK_STUB(833AD06C)
R6V_DMSDK_THUNK_STUB(833AD07C)
R6V_DMSDK_THUNK_STUB(833AD08C)
R6V_DMSDK_THUNK_STUB(833AD09C)
R6V_DMSDK_THUNK_STUB(833AD0AC)
R6V_DMSDK_THUNK_STUB(833AD0BC)
R6V_DMSDK_THUNK_STUB(833AD0CC)
R6V_DMSDK_THUNK_STUB(833AD0DC)
R6V_DMSDK_THUNK_STUB(833AD0EC)
R6V_DMSDK_THUNK_STUB(833AD0FC)
R6V_DMSDK_THUNK_STUB(833AD10C)
R6V_DMSDK_THUNK_STUB(833AD11C)
R6V_DMSDK_THUNK_STUB(833AD12C)
R6V_DMSDK_THUNK_STUB(833AD13C)
R6V_DMSDK_THUNK_STUB(833AD14C)
R6V_DMSDK_THUNK_STUB(833AD15C)
R6V_DMSDK_THUNK_STUB(833AD16C)
R6V_DMSDK_THUNK_STUB(833AD17C)
R6V_DMSDK_THUNK_STUB(833AD18C)

#undef R6V_DMSDK_THUNK_STUB
