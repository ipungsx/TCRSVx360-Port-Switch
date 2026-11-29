// r6v - the game's graphics system on the Switch (r6v_gpu.cpp).

#pragma once

#include <cstdint>
#include <memory>

#include <rex/system/interfaces/graphics.h>

namespace r6v::gpu {

// Stands in for the Xbox 360 GPU: answers what the game's Direct3D waits for, and reads its command ring.
std::unique_ptr<rex::system::IGraphicsSystem> CreateGraphicsSystem();

// The game's gamma ramp as Direct3D keeps it after D3DDevice_SetGammaRamp (three planes of 256 big-endian u16).
void PonerRampaGamma(const uint8_t* rampa_be);

}  // namespace r6v::gpu
