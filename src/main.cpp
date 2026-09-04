#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cinttypes>

#define C_RED       "\033[31m"
#define C_YELLOW    "\033[33m"
#define C_CYAN      "\033[36m"
#define C_GREEN     "\033[32m"
#define NONE        "\033[0m"


constexpr bool k_enable_validation = true;

static void print_api_version(uint32_t api_version);
static bool fill_enabled_extensions_layers(std::vector<const char*>& enabled_layers, std::vector<const char*>& enabled_extensions);
static VkResult get_physical_devices(std::vector<VkPhysicalDevice>& devices, VkInstance instance);
static const char* get_device_type_name(VkPhysicalDeviceType t);
static bool check_validation_layer_support();
static void fill_debug_create_info(VkDebugUtilsMessengerCreateInfoEXT& info);
static VkResult create_debug_utils_messenger(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT& debug_create_info, VkDebugUtilsMessengerEXT& messenger);

int main() {
    uint32_t api_version = 0;
    if (const VkResult vk_result = vkEnumerateInstanceVersion(&api_version); vk_result != VK_SUCCESS) {
        std::printf("vkEnumerateInstanceVersion() failed: 0x%x\n", vk_result);
        return 1;
    }
    print_api_version(api_version);

    bool debug_utils_enabled = false;
    std::vector<const char*> enabled_layers;
    std::vector<const char*> enabled_extensions;
    if ( k_enable_validation) {
        if (const bool result = fill_enabled_extensions_layers(enabled_layers, enabled_extensions); result) {
            debug_utils_enabled = true;
        }else {
            std::printf("\nVK_LAYER_KHRONOS_validation unavailable\n");
        }
    }

    VkDebugUtilsMessengerCreateInfoEXT debug_create_info = {};
    fill_debug_create_info(debug_create_info);

    VkApplicationInfo app_info = {};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "gpu playground";
    app_info.apiVersion = VK_API_VERSION_1_3;

    VkInstanceCreateInfo create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &app_info;
    create_info.pNext = debug_utils_enabled ? &debug_create_info : nullptr;

    create_info.enabledLayerCount = enabled_layers.size();
    create_info.ppEnabledLayerNames = enabled_layers.data();

    create_info.enabledExtensionCount = enabled_extensions.size();
    create_info.ppEnabledExtensionNames = enabled_extensions.data();

    VkInstance instance = VK_NULL_HANDLE;
    VkResult r = vkCreateInstance(&create_info, nullptr, &instance);

    if (r != VK_SUCCESS) {
        std::printf("vkCreateInstance() failed: 0x%x\n", r);
        return 1;
    }

    auto pfn_destroy_messenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT" ));

    //criação do messenger
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    if (debug_utils_enabled) {
        if (const VkResult result_create_messenger = create_debug_utils_messenger(instance, debug_create_info, messenger); result_create_messenger != VK_SUCCESS) {
            std::printf("result_create_messenger() failed: 0x%x\n", result_create_messenger);
        }
    }

    std::vector<VkPhysicalDevice> devices;
    if (const VkResult vk_result = get_physical_devices(devices, instance); vk_result !=VK_SUCCESS) {
        std::printf("get_physical_devices() failed: 0x%x\n", vk_result);
    }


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

    return 0;
}

static void print_api_version(const uint32_t api_version) {
    std::printf("Vulkan loader report the version %u.%u.%u (variant %u)\n",
        VK_API_VERSION_MAJOR(api_version),
        VK_API_VERSION_MINOR(api_version),
        VK_API_VERSION_PATCH(api_version),
        VK_API_VERSION_VARIANT(api_version)
        );
}

static bool fill_enabled_extensions_layers(std::vector<const char*>& enabled_layers, std::vector<const char*>& enabled_extensions) {
    if (check_validation_layer_support()) {
        enabled_extensions.push_back( VK_EXT_DEBUG_UTILS_EXTENSION_NAME );
        enabled_layers.push_back("VK_LAYER_KHRONOS_validation");

        return true;
    }else {
        return false;
    }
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

static VkResult create_debug_utils_messenger(const VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT& debug_create_info, VkDebugUtilsMessengerEXT& messenger) {
    auto pfn_create_messenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT" ));

    if (pfn_create_messenger != nullptr) {
        return pfn_create_messenger (instance, &debug_create_info, nullptr, &messenger);
    }else {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

static bool check_validation_layer_support() {
    bool contains_VK_LAYER_KHRONOS_validation = false;
    uint32_t property_count;
    if (vkEnumerateInstanceLayerProperties(&property_count, nullptr) != VK_SUCCESS)
        return false;

    std::vector<VkLayerProperties> layer_properties(property_count);
    if (vkEnumerateInstanceLayerProperties(&property_count, layer_properties.data()))
        return false;

    for (const VkLayerProperties& layer_propertie : layer_properties) {
        if (std::strcmp(layer_propertie.layerName, "VK_LAYER_KHRONOS_validation") == 0 ) {
            contains_VK_LAYER_KHRONOS_validation = true;
        }
        //printf("%s\n", layer_propertie.layerName);
    }

    return contains_VK_LAYER_KHRONOS_validation;
}

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    const VkDebugUtilsMessageSeverityFlagBitsEXT        severity,
    const VkDebugUtilsMessageTypeFlagsEXT               type,
    const VkDebugUtilsMessengerCallbackDataEXT*         data,
    void*                                               user_data)
{
    (void)type,
    (void)user_data;

    const char* sev = "VERBOSE";
    const char* color = C_GREEN;

    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        sev = "ERROR";
        color = C_RED;
    }
    else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        sev = "WARNING";
        color = C_YELLOW;
    }
    else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        sev = "INFO";
        color = NONE;
    }

    const char* id = data->pMessageIdName ? data->pMessageIdName : "(sem id)";

    std::fprintf(stderr, "\n%s[validation %s] %s\n%s\n\n",color, sev, id, data->pMessage);

    return VK_FALSE;
}

static void fill_debug_create_info(VkDebugUtilsMessengerCreateInfoEXT& info) {
    info = {};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    info.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT    |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    info.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT     |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT  |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = debug_callback;
    info.pUserData = nullptr;
}


