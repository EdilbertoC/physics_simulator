//
// Created by Neto on 04/09/2026.
//
#pragma once
#include <vector>
#include <vulkan/vulkan.h>

#ifndef GPU_PLAYGROUND_INIT_H
#define GPU_PLAYGROUND_INIT_H

namespace VkHelper {
    class Init {
        public:
        static bool fill_enabled_extensions_layers(std::vector<const char*>& enabled_layers, std::vector<const char*>& enabled_extensions);
        static bool check_validation_layer_support();
        static void fill_debug_create_info(VkDebugUtilsMessengerCreateInfoEXT& info);
        static VkResult create_vulkan_instance(VkInstance& instance, const VkDebugUtilsMessengerCreateInfoEXT* debug_create_info, const std::vector<const char*>& enabled_layers, const std::vector<const char*>& enabled_extensions);
        static VkResult create_debug_utils_messenger(const VkInstance& instance, const VkDebugUtilsMessengerCreateInfoEXT& debug_create_info, VkDebugUtilsMessengerEXT& messenger);
        static VkResult init_vulkan_instance(VkInstance& instance, bool& debug_utils_enabled, bool enable_validation);
    };
} // VkHelper

#endif //GPU_PLAYGROUND_INIT_H
