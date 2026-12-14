// nfsc - graphics profiles ("original" / "remix").

#include "profiles.h"

#include <array>
#include <cstdlib>
#include <format>

#include <rex/logging/log_category.h>
#include <rex/settings_registry.h>

#include "display.h"
#include "settings.h"

namespace nfsc {

namespace {

struct ProfileValue {
  std::string_view setting;
  std::string_view original;
  std::string_view remix;
};

// "original": what the Xbox 360 shows. Accurate EDRAM emulation via fragment shader
// interlock, the game's own texture filtering, native 720p with the game's 2x MSAA.
// "remix": host render targets (fbo) instead of the interlocked EDRAM path, rendered
// at the scale that covers the monitor ("auto": 2x on 1080p and 1440p, 3x on 4K) with 16x
// anisotropic filtering. The interlocked path keeps an RTX 5080 at 94-97% in races at 60
// fps; host render targets need ~68% and looked identical in side-by-side captures.
constexpr std::array kProfileValues = {
    ProfileValue{"gpu.vulkan.render_target_path", "fsi", "fbo"},
    ProfileValue{"gpu.anisotropic_override", "-1", "5"},
    ProfileValue{"gpu.resolution_scale_x", "1", "auto"},
    ProfileValue{"gpu.resolution_scale_y", "1", "auto"},
    ProfileValue{"gpu.xenos.native_2x_msaa", "true", "true"},
    ProfileValue{"gpu.xenos.swap_post_effect", "none", "none"},
    // The game presents on every vblank and times its simulation by the clock, so the guest
    // vblank rate (gpu.vblank_rate, set from this by ApplyFrameRateLimit) is the frame cap:
    // 30 fps like the Xbox 360 (which never reached 60), or the monitor's rate, because a
    // limit the monitor can't divide shows some frames longer than others (120 fps on 144 Hz
    // repeats every fifth). Race timers run in real time at 30, 60, 120 and 240.
    ProfileValue{"nfsc.frame_rate_limit", "30", "monitor"},
    // The SDK forgets every CPU-uploaded page at the end of each frame by default (a
    // workaround for other games), so all vertex data used in a frame is uploaded again in
    // the next. Carbon doesn't need it; off was ~3% faster on SDK v0.10.
    ProfileValue{"gpu.xenos.clear_memory_page_state", "false", "false"},
    // Immediate presentation showed only black on NVIDIA (RTX 5080, layered DXGI present)
    // on SDK v0.10; mailbox and FIFO work.
    ProfileValue{"gpu.vulkan.allow_present_mode_immediate", "false", "false"},
    // Not graphics, but a sensible default for both: keyboard controls next to a
    // controller (the input system merges both devices for player 1).
    ProfileValue{"hid.mnk_mode", "true", "true"},
    // The keyboard as PC players expect it, on top of the SDK's mapping: W and S also give
    // throttle and brake (the left stick's up and down do nothing in a race), Esc is Start
    // (pause, skip a video) and Enter confirms like A. Backspace stays B (back).
    ProfileValue{"hid.keybind_right_trigger", "W,E,O", "W,E,O"},
    ProfileValue{"hid.keybind_left_trigger", "S,Q,I", "S,Q,I"},
    ProfileValue{"hid.keybind_start", "Escape,X", "Escape,X"},
    ProfileValue{"hid.keybind_a", "Semicolon,Space,Return", "Semicolon,Space,Return"},
    // The controller keeps working while another window has the focus, such as a browser
    // on a second monitor (players reported the game "freezing" there). Pausing in the
    // background is a choice of its own: nfsc.pause_in_background.
    ProfileValue{"hid.background_input", "true", "true"},
    // The console's start with its logos and videos, or straight to the menu.
    ProfileValue{"nfsc.skip_intro", "false", "true"},
};

std::string g_active_profile = "original";

}  // namespace

std::string ProfileDefault(std::string_view profile, std::string_view setting) {
  for (const auto& value : kProfileValues) {
    if (value.setting == setting) {
      const std::string_view chosen = profile == "remix" ? value.remix : value.original;
      return chosen == "auto" ? std::to_string(MonitorResolutionScale()) : std::string(chosen);
    }
  }
  return {};
}

double FrameRateLimit(std::string_view limit) {
  if (limit == "monitor") {
    return MonitorFrameRate();
  }
  return std::strtod(std::string(limit).c_str(), nullptr);
}

void ApplyFrameRateLimit() {
  const std::string limit = Settings().frame_rate_limit.Get();
  const double rate = FrameRateLimit(limit);
  if (rate < 24.0 || rate > 1000.0) {
    REXLOG_WARN("nfsc: frame rate limit '{}' is not monitor or 24 to 1000", limit);
    return;
  }
  auto result =
      REX_SETTINGS().SetText(rex::SettingLayer::kTitle, "gpu.vblank_rate", std::format("{}", rate));
  if (!result) {
    // A gpu.vblank_rate in nfsc.toml or on the command line holds a higher layer.
    REXLOG_INFO("nfsc: frame rate limit {} not applied, gpu.vblank_rate is set to {}", rate,
                SettingText("gpu.vblank_rate"));
    return;
  }
  REXLOG_INFO("nfsc: frame rate limit {} ({:g} fps)", limit, rate);
}

std::string ActiveProfile() {
  return g_active_profile;
}

void ApplyProfile(std::string_view profile) {
  g_active_profile = std::string(profile);
  auto& registry = REX_SETTINGS();
  for (const auto& value : kProfileValues) {
    const std::string text = ProfileDefault(profile, value.setting);
    if (auto result = registry.SetText(rex::SettingLayer::kTitle, value.setting, text); !result) {
      REXLOG_WARN("nfsc: profile value {} = {}: {}", value.setting, text,
                  result.error().GetDescription());
    }
  }
  REXLOG_INFO("nfsc: graphics profile '{}'", profile);
}

}  // namespace nfsc
