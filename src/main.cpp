#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cinttypes>
#include "VkHelper/Init.h"

#define C_RED       "\033[31m"
#define C_YELLOW    "\033[33m"
#define C_CYAN      "\033[36m"
#define C_GREEN     "\033[32m"
#define NONE        "\033[0m"


constexpr bool k_enable_validation = true;

static const char* get_device_type_name(VkPhysicalDeviceType t);
static void print_api_version(uint32_t api_version);
static void print_devices(const std::vector<VkPhysicalDevice>& devices);
static VkResult get_physical_devices(std::vector<VkPhysicalDevice>& devices, VkInstance instance);

int main() {
    uint32_t api_version = 0;
    if (const VkResult vk_result = vkEnumerateInstanceVersion(&api_version); vk_result != VK_SUCCESS) {
        std::printf("vkEnumerateInstanceVersion() failed: 0x%x\n", vk_result);
        return 1;
    }
    print_api_version(api_version);

    bool debug_utils_enabled = false;
    VkInstance instance = VK_NULL_HANDLE;
    if (const VkResult vk_result = VkHelper::Init::init_vulkan_instance(instance, debug_utils_enabled, k_enable_validation); vk_result != VK_SUCCESS) {
        std::printf("create_vulkan_instance() failed: 0x%x\n", vk_result);
        return 1;
    }

    auto pfn_destroy_messenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT" ));

    std::vector<VkPhysicalDevice> devices;
    if (const VkResult vk_result = get_physical_devices(devices, instance); vk_result !=VK_SUCCESS) {
        std::printf("get_physical_devices() failed: 0x%x\n", vk_result);
    }
    print_devices(devices);

    return 0;
}

static void print_devices(const std::vector<VkPhysicalDevice>& devices) {
    for (int i = 0; i < devices.size(); i++) {
        VkPhysicalDevice device = devices[i];
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(device, &properties);
        const char* device_type_name = get_device_type_name(properties.deviceType);

        std::printf("\n[%i] %s\n    Type: %s\n    ApiVersion: ", i,properties.deviceName, device_type_name);

        std::printf("%u.%u.%u (variant %u)\n",
            VK_API_VERSION_MAJOR(properties.apiVersion),
            VK_API_VERSION_MINOR(properties.apiVersion),
            VK_API_VERSION_PATCH(properties.apiVersion),
            VK_API_VERSION_VARIANT(properties.apiVersion)
        );

        VkPhysicalDeviceMemoryProperties device_memory_properties;
        vkGetPhysicalDeviceMemoryProperties(device, &device_memory_properties);

        std::printf("    VendorId: ");
        printf("0x%" PRIx32  "\n    Heaps: %i\n",properties.vendorID, device_memory_properties.memoryHeapCount);

        for (int j = 0; j < device_memory_properties.memoryHeapCount; j++) {
            const VkMemoryHeap heap = device_memory_properties.memoryHeaps[j];

            const VkDeviceSize size = heap.size / (1024 * 1024);
            printf("        [%i] Size: %" PRIu64 "MiB ",j, static_cast<uint64_t>(size));

            if ((heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0) {
                printf(" -LOCAL DEVICE\n");
            }else {
                printf(" --\n");
            }
        }

        if (i < devices.size() - 1) {
            std::printf("\n\n");
        }else {
            std::printf("\n");
        }
    }
}

static void print_api_version(const uint32_t api_version) {
    std::printf("Vulkan loader report the version %u.%u.%u (variant %u)\n",
        VK_API_VERSION_MAJOR(api_version),
        VK_API_VERSION_MINOR(api_version),
        VK_API_VERSION_PATCH(api_version),
        VK_API_VERSION_VARIANT(api_version)
        );
}

static VkResult get_physical_devices(std::vector<VkPhysicalDevice>& devices, const VkInstance instance) {
    uint32_t device_count;
    if (const VkResult vk_result = vkEnumeratePhysicalDevices(instance, &device_count, nullptr); vk_result != VK_SUCCESS) {
        return vk_result;
    }
    std::vector<VkPhysicalDevice> list(device_count);
    if (const VkResult vk_result = vkEnumeratePhysicalDevices(instance, &device_count, list.data()); vk_result != VK_SUCCESS) {
        return vk_result;
    }
    devices = list;
    return VK_SUCCESS;
}

static const char* get_device_type_name(const VkPhysicalDeviceType t) {
    switch (t) {
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "INTEGRATED_GPU";
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:   return "DISCRETE_GPU";
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:    return "VIRTUAL_GPU";
        case VK_PHYSICAL_DEVICE_TYPE_CPU:            return "CPU";
        case VK_PHYSICAL_DEVICE_TYPE_OTHER:          return "OTHER";
        default:                                     return "UNKNOWN";
    }
}

