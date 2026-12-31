#ifndef L_PHYSICAL_DEVICE_H_
#define L_PHYSICAL_DEVICE_H_

#include "common.h"
void pickPhysicalDevice(Vulkan *vulkan);

#if defined(PHYSICAL_DEVICE_IMPLEMENTATION)
    void pickPhysicalDevice(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->instance) instance = vulkan->instance;
        
        /* =================================================================================== */
        
        typeof(vulkan->physicalDevice) *physicalDevice = &vulkan->physicalDevice;
        typeof(vulkan->msaaSamples) *msaaSamples = &vulkan->msaaSamples;
        typeof(vulkan->graphicsQueueIndex) *graphicsQueueIndex = &vulkan->graphicsQueueIndex;
        
        /* =================================================================================== */
        
        uint32_t physicalDeviceCount;
        result = vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr);
        assert(result == VK_SUCCESS);

        VkPhysicalDevice *physicalDevices = malloc(sizeof(*physicalDevices) * physicalDeviceCount);
        result = vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, physicalDevices);
        assert(result == VK_SUCCESS);

        VkPhysicalDeviceProperties2 physicalDeviceProperties = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
            .pNext = nullptr,
            .properties = {}
        };
        for (uint32_t i = 0; i < physicalDeviceCount; ++i) {
            vkGetPhysicalDeviceProperties2(physicalDevices[i], &physicalDeviceProperties);
            printf("- Supported physical device: [%s]\n", physicalDeviceProperties.properties.deviceName);
        }
        for (uint32_t i = 0; i < physicalDeviceCount; ++i) {
            vkGetPhysicalDeviceProperties2(physicalDevices[i], &physicalDeviceProperties); 
            if (physicalDeviceProperties.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                *physicalDevice = physicalDevices[i];
                printf("- Selected physical device: [%s]\n", physicalDeviceProperties.properties.deviceName);
                break;
            }
        }
        free(physicalDevices);
    
        VkSampleCountFlagBits sampleCount[] = {
            VK_SAMPLE_COUNT_64_BIT,
            VK_SAMPLE_COUNT_32_BIT,
            VK_SAMPLE_COUNT_16_BIT,
            VK_SAMPLE_COUNT_8_BIT,
            VK_SAMPLE_COUNT_4_BIT,
            VK_SAMPLE_COUNT_2_BIT,
            VK_SAMPLE_COUNT_1_BIT
        };
        
        vkGetPhysicalDeviceProperties2(*physicalDevice, &physicalDeviceProperties);

        VkSampleCountFlags sampleCounts = physicalDeviceProperties.properties.limits.framebufferColorSampleCounts &
            physicalDeviceProperties.properties.limits.framebufferDepthSampleCounts;

        for (size_t i = 0, n = ARRAY_SIZE(sampleCount); i < n; ++i) {
            if (sampleCounts & sampleCount[i]) {
                *msaaSamples = sampleCount[i];
                break;
            }
        }
        printf("- MSAA: [x%u]\n", *msaaSamples);
    
        /* =================================================================================== */
    
        uint32_t queueFamilyPropertyCount;
        vkGetPhysicalDeviceQueueFamilyProperties2(*physicalDevice, &queueFamilyPropertyCount, nullptr);
        VkQueueFamilyProperties2 *queueFamilyProperties = malloc(sizeof(*queueFamilyProperties) * queueFamilyPropertyCount);
        assert(queueFamilyProperties);
    
        for (uint32_t i = 0; i < queueFamilyPropertyCount; ++i) {
            queueFamilyProperties[i] = (VkQueueFamilyProperties2) {
                .sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2,
                .pNext = nullptr,
                .queueFamilyProperties = {}
            }; 
        }
        vkGetPhysicalDeviceQueueFamilyProperties2(*physicalDevice, &queueFamilyPropertyCount, queueFamilyProperties);
        *graphicsQueueIndex = UINT32_MAX;
        for (uint32_t i = 0; i < queueFamilyPropertyCount; ++i) {
            if (queueFamilyProperties[i].queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
                *graphicsQueueIndex = i;
                break;
            }
        }
        assert(*graphicsQueueIndex != UINT32_MAX);
        free(queueFamilyProperties);
    }
#endif
#endif
