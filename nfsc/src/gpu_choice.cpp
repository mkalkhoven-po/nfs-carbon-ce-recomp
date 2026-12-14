// nfsc - which GPU the game renders on (see gpu_choice.h).

#include "gpu_choice.h"

#include <cstdint>
#include <cstring>
#include <format>
#include <string>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/settings_registry.h>

#include "settings.h"

#if defined(_WIN32)
#include <windows.h>
#endif
// NvOptimusEnablement and AmdPowerXpressRequestHighPerformance, which put a laptop on its
// dedicated GPU, come from the SDK (rexglue_setup_target adds them to nfsc.exe).

namespace nfsc {

void UseVulkan() {
  // "any" is the SDK default: no choice made.
  if (const std::string driver = SettingText("gpu.driver"); driver != "vulkan" && driver != "any") {
    REXLOG_WARN("nfsc: gpu.driver {} is not supported, using vulkan", driver);
  }
  if (auto result = REX_SETTINGS().SetText(rex::SettingLayer::kLock, "gpu.driver", "vulkan");
      !result) {
    REXLOG_WARN("nfsc: could not select Vulkan: {}", result.error().GetDescription());
  }
}

#if defined(_WIN32)

namespace {

// Just what the device query needs from vulkan_core.h; the SDK doesn't install the Vulkan
// headers.
struct VkApplicationInfo {
  int32_t sType;  // VK_STRUCTURE_TYPE_APPLICATION_INFO = 0
  const void* pNext;
  const char* pApplicationName;
  uint32_t applicationVersion;
  const char* pEngineName;
  uint32_t engineVersion;
  uint32_t apiVersion;
};
struct VkInstanceCreateInfo {
  int32_t sType;  // VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1
  const void* pNext;
  uint32_t flags;
  const VkApplicationInfo* pApplicationInfo;
  uint32_t enabledLayerCount;
  const char* const* ppEnabledLayerNames;
  uint32_t enabledExtensionCount;
  const char* const* ppEnabledExtensionNames;
};
// The start of VkPhysicalDeviceProperties. The rest (limits, sparse properties) lands in the
// padding of the buffer it is read into.
struct VkPhysicalDevicePropertiesStart {
  uint32_t apiVersion;
  uint32_t driverVersion;
  uint32_t vendorID;
  uint32_t deviceID;
  int32_t deviceType;
  char deviceName[256];
};
constexpr int32_t kVkSuccess = 0;
constexpr int32_t kDiscreteGpu = 2;  // VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
constexpr uint32_t kVkApiVersion1_0 = 1u << 22;

using VkInstance = struct VkInstanceOpaque*;
using VkPhysicalDevice = struct VkPhysicalDeviceOpaque*;
using GetInstanceProcAddr = void*(__stdcall*)(VkInstance, const char*);
using CreateInstance = int32_t(__stdcall*)(const VkInstanceCreateInfo*, const void*, VkInstance*);
using DestroyInstance = void(__stdcall*)(VkInstance, const void*);
using EnumeratePhysicalDevices = int32_t(__stdcall*)(VkInstance, uint32_t*, VkPhysicalDevice*);
using GetPhysicalDeviceProperties = void(__stdcall*)(VkPhysicalDevice, void*);

struct Gpu {
  std::string name;
  int32_t type;
};

const char* TypeName(int32_t type) {
  switch (type) {
    case 1:
      return "integrated";
    case kDiscreteGpu:
      return "dedicated";
    case 3:
      return "virtual";
    case 4:
      return "software";
    default:
      return "other";
  }
}

// The Vulkan GPUs in the order the SDK sees them (the loader's order).
std::vector<Gpu> ListVulkanGpus() {
  std::vector<Gpu> gpus;
  HMODULE vulkan = LoadLibraryW(L"vulkan-1.dll");
  if (!vulkan) {
    return gpus;
  }
  auto get_proc = reinterpret_cast<GetInstanceProcAddr>(
      reinterpret_cast<void*>(GetProcAddress(vulkan, "vkGetInstanceProcAddr")));
  auto create = get_proc ? reinterpret_cast<CreateInstance>(get_proc(nullptr, "vkCreateInstance"))
                         : nullptr;
  VkInstance instance = nullptr;
  VkApplicationInfo app = {0, nullptr, "nfsc", 0, "nfsc", 0, kVkApiVersion1_0};
  VkInstanceCreateInfo info = {1, nullptr, 0, &app, 0, nullptr, 0, nullptr};
  if (create && create(&info, nullptr, &instance) == kVkSuccess && instance) {
    auto destroy =
        reinterpret_cast<DestroyInstance>(get_proc(instance, "vkDestroyInstance"));
    auto enumerate = reinterpret_cast<EnumeratePhysicalDevices>(
        get_proc(instance, "vkEnumeratePhysicalDevices"));
    auto properties = reinterpret_cast<GetPhysicalDeviceProperties>(
        get_proc(instance, "vkGetPhysicalDeviceProperties"));
    uint32_t count = 0;
    if (enumerate && properties && enumerate(instance, &count, nullptr) == kVkSuccess && count) {
      std::vector<VkPhysicalDevice> devices(count);
      if (enumerate(instance, &count, devices.data()) >= kVkSuccess) {
        devices.resize(count);
        for (VkPhysicalDevice device : devices) {
          alignas(8) unsigned char buffer[4096] = {};
          properties(device, buffer);
          const auto* start = reinterpret_cast<const VkPhysicalDevicePropertiesStart*>(buffer);
          gpus.push_back({std::string(start->deviceName, strnlen(start->deviceName, 255)),
                          start->deviceType});
        }
      }
    }
    if (destroy) {
      destroy(instance, nullptr);
    }
  }
  FreeLibrary(vulkan);
  return gpus;
}

}  // namespace

void PreferDiscreteGpu() {
  if (SettingText("gpu.driver") != "vulkan" || ChosenByPlayer("gpu.vulkan.device")) {
    return;
  }
  const std::vector<Gpu> gpus = ListVulkanGpus();
  std::string list;
  int discrete = -1;
  for (size_t i = 0; i < gpus.size(); i++) {
    list += std::format("{}{}: {} ({})", i ? ", " : "", i, gpus[i].name, TypeName(gpus[i].type));
    if (discrete < 0 && gpus[i].type == kDiscreteGpu) {
      discrete = static_cast<int>(i);
    }
  }
  REXLOG_INFO("nfsc: Vulkan GPUs: {}", gpus.empty() ? std::string("none found") : list);
  if (gpus.size() < 2 || discrete < 0) {
    return;
  }
  if (auto result = REX_SETTINGS().SetText(rex::SettingLayer::kTitle, "gpu.vulkan.device",
                                           std::to_string(discrete));
      !result) {
    REXLOG_WARN("nfsc: could not select GPU {}: {}", discrete, result.error().GetDescription());
    return;
  }
  REXLOG_INFO("nfsc: rendering on GPU {} ({}), the dedicated one; gpu.vulkan.device chooses "
              "another",
              discrete, gpus[discrete].name);
}

#else

void PreferDiscreteGpu() {}

#endif

}  // namespace nfsc
