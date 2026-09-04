//
// Created by Neto on 04/09/2026.
//

#include "../../include/VkHelper/Init.h"
#define C_RED       "\033[31m"
#define C_YELLOW    "\033[33m"
#define C_GREEN     "\033[32m"
#define NONE        "\033[0m"

namespace VkHelper {
    bool Init::fill_enabled_extensions_layers(std::vector<const char *> &enabled_layers,
        std::vector<const char *> &enabled_extensions) {
        if (check_validation_layer_support()) {
            enabled_extensions.push_back( VK_EXT_DEBUG_UTILS_EXTENSION_NAME );
            enabled_layers.push_back("VK_LAYER_KHRONOS_validation");

            return true;
        }else {
            return false;
        }
    }

    bool Init::check_validation_layer_support() {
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

    void Init::fill_debug_create_info(VkDebugUtilsMessengerCreateInfoEXT &info) {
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

    VkResult Init::create_vulkan_instance(VkInstance&instance,
        const VkDebugUtilsMessengerCreateInfoEXT *debug_create_info, const std::vector<const char *> &enabled_layers,
        const std::vector<const char *> &enabled_extensions) {
        VkApplicationInfo app_info = {};
        app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName = "physics_simulator";
        app_info.apiVersion = VK_API_VERSION_1_3;

        VkInstanceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create_info.pApplicationInfo = &app_info;
        create_info.pNext = debug_create_info;

        create_info.enabledLayerCount = enabled_layers.size();
        create_info.ppEnabledLayerNames = enabled_layers.data();

        create_info.enabledExtensionCount = enabled_extensions.size();
        create_info.ppEnabledExtensionNames = enabled_extensions.data();

        return vkCreateInstance(&create_info, nullptr, &instance);
    }

    VkResult Init::create_debug_utils_messenger(const VkInstance& instance,
        const VkDebugUtilsMessengerCreateInfoEXT &debug_create_info, VkDebugUtilsMessengerEXT&messenger) {
        auto pfn_create_messenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT" ));

        if (pfn_create_messenger != nullptr) {
            return pfn_create_messenger (instance, &debug_create_info, nullptr, &messenger);
        }else {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
    }

    VkResult Init::init_vulkan_instance(VkInstance&instance, bool &debug_utils_enabled, bool enable_validation) {
        VkDebugUtilsMessengerCreateInfoEXT debug_create_info = {};
        const VkDebugUtilsMessengerCreateInfoEXT* ptr_debug_create_info = nullptr;
        std::vector<const char*> enabled_layers;
        std::vector<const char*> enabled_extensions;
        if ( enable_validation) {
            if (const bool result = fill_enabled_extensions_layers(enabled_layers, enabled_extensions); !result) {
                return VK_ERROR_EXTENSION_NOT_PRESENT;
            }
            fill_debug_create_info(debug_create_info);
            ptr_debug_create_info = &debug_create_info;
            debug_utils_enabled = true;
        }

        if (const VkResult vk_result = create_vulkan_instance(instance, ptr_debug_create_info, enabled_layers, enabled_extensions); vk_result != VK_SUCCESS) {
            return vk_result;
        }

        if (debug_utils_enabled) {
            VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
            if (const VkResult vk_result = create_debug_utils_messenger(instance, debug_create_info, messenger); vk_result != VK_SUCCESS) {
                return vk_result;
            }
        }

        return VK_SUCCESS;
    }
} // VkHelper