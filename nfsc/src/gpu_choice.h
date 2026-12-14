// nfsc - which GPU the game renders on.

#pragma once

namespace nfsc {

// On a PC with more than one Vulkan GPU (a laptop with an Intel or AMD chip next to an
// NVIDIA or AMD card), selects the first dedicated one at the title layer. The SDK picks
// by features only, so an integrated chip listed first wins otherwise. Does nothing when
// the player chose gpu.vulkan.device or another driver. Call from App::OnConfigure.
void PreferDiscreteGpu();

}  // namespace nfsc
