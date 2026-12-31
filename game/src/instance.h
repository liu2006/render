#ifndef L_INSTANCE_H_
#define L_INSTANCE_H_

#include "common.h"
void createInstance(Vulkan *vulkan);

#if defined(INSTANCE_IMPLEMENTATION)
    void createInstance(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->instance) *instance = &vulkan->instance;
        typeof(vulkan->surface) *surface = &vulkan->surface;
        typeof(vulkan->window) window = vulkan->window;
        
        /* =================================================================================== */
        
        uint32_t apiVersion;
        result = vkEnumerateInstanceVersion(&apiVersion);
        assert(result == VK_SUCCESS);
        API_VERSION(apiVersion);

        /* =================================================================================== */
    
        const VkApplicationInfo appInfo = {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pNext = nullptr,
            .pApplicationName = "vulkan",
            .applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
            .pEngineName = "No engine",
            .engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
            .apiVersion = apiVersion
        };

        uint32_t glfwExtensionCount;
        const char **glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        printf("- Required vulkan instance extension: [%s]\n", *glfwExtensions);

        /* =================================================================================== */
    
        const char *layers[] = LAYERS;
        VkInstanceCreateInfo instanceInfo = {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .pApplicationInfo = &appInfo,
            .enabledLayerCount = ARRAY_SIZE(layers),
            .ppEnabledLayerNames = layers,
            .enabledExtensionCount = glfwExtensionCount,
            .ppEnabledExtensionNames = glfwExtensions
        };
        
        result = vkCreateInstance(&instanceInfo, nullptr, instance);
        assert(result == VK_SUCCESS);
        
        result = glfwCreateWindowSurface(*instance, window, nullptr, surface);
        assert(result == VK_SUCCESS);
    }
#endif
#endif
