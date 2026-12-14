// nfsc - which GPU the game renders on.

#pragma once

namespace nfsc {

// Locks gpu.driver to Vulkan, the only graphics API we test (the SDK picks Direct3D 12 on
// Windows by default). Overrides a gpu.driver in nfsc.toml, such as d3d12 chosen in PC
// SETTINGS of v0.77 or older. Call from App::OnConfigure, before PreferDiscreteGpu.
void UseVulkan();

// On a PC with more than one Vulkan GPU (a laptop with an Intel or AMD chip next to an
// NVIDIA or AMD card), selects the first dedicated one at the title layer. The SDK picks
// by features only, so an integrated chip listed first wins otherwise. Does nothing when
// the player chose gpu.vulkan.device or another driver. Call from App::OnConfigure.
void PreferDiscreteGpu();

}  // namespace nfsc
