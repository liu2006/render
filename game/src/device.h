#ifndef L_DEVICE_H_
#define L_DEVICE_H_

#include "common.h"

void createDevice(Vulkan *vulkan);

#if defined(DEVICE_IMPLEMENTATION)
    void createDevice(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS; 
        typeof(vulkan->physicalDevice) physicalDevice = vulkan->physicalDevice;
        
        /* =================================================================================== */
        
        typeof(vulkan->device) *device = &vulkan->device;
        typeof(vulkan->graphicsQueue) *graphicsQueue = &vulkan->graphicsQueue;
        typeof(vulkan->graphicsQueueIndex) graphicsQueueIndex = vulkan->graphicsQueueIndex;
        
        /* =================================================================================== */
        
        float graphicsQueuePriorities = 1.0f;
        VkDeviceQueueCreateInfo queueInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .queueFamilyIndex = graphicsQueueIndex,
            .queueCount = 1,
            .pQueuePriorities = &graphicsQueuePriorities
        };
    
        const char *deviceExtensions[] = DEVICE_EXTENSIONS;
        for (size_t i = 0, n = ARRAY_SIZE(deviceExtensions); i < n; ++i) {
            printf("- Required vulkan device extension: [%s]\n", deviceExtensions[i]);
        }

        VkPhysicalDeviceVulkan13Features vulkan13Features = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = nullptr,
            .dynamicRendering = VK_TRUE,
            .synchronization2 = VK_TRUE
        };
        VkPhysicalDeviceFeatures2 deviceFeatures = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &vulkan13Features,
            .features = {
                .sampleRateShading = VK_TRUE
            }
        };
        VkDeviceCreateInfo deviceInfo = {
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = &deviceFeatures,
            .flags = 0,
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &queueInfo,
            .enabledLayerCount = 0,
            .ppEnabledLayerNames = nullptr,
            .enabledExtensionCount = ARRAY_SIZE(deviceExtensions),
            .ppEnabledExtensionNames = deviceExtensions,
            .pEnabledFeatures = nullptr
        };
    
        result = vkCreateDevice(physicalDevice, &deviceInfo, nullptr, device);
        assert(result == VK_SUCCESS);
        vkGetDeviceQueue(*device, graphicsQueueIndex, 0, graphicsQueue);
    }
#endif
#endif
