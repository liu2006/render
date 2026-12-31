#ifndef L_COLOR_RESOURCES_H_
#define L_COLOR_RESOURCES_H_

#include "common.h"

void createColorResources(Vulkan *vulkan);

#if defined(COLOR_RESOUCES_IMPLEMENTATION)
    void createColorResources(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->physicalDevice) physicalDevice = vulkan->physicalDevice;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->imageExtent) imageExtent = vulkan->imageExtent;
        typeof(vulkan->surfaceFormat) surfaceFormat = vulkan->surfaceFormat;
        typeof(vulkan->msaaSamples) msaaSamples = vulkan->msaaSamples;
        
        /* =================================================================================== */
        
        typeof(vulkan->colorImage) *colorImage = &vulkan->colorImage;
        typeof(vulkan->colorImageView) *colorImageView = &vulkan->colorImageView;
        typeof(vulkan->colorImageMemory) *colorImageMemory = &vulkan->colorImageMemory;
        
        /* =================================================================================== */
    
        VkMemoryRequirements2 memoryRequirements = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
            .pNext = nullptr,
            .memoryRequirements = {}
        };
        
        VkPhysicalDeviceMemoryProperties2 memoryProperties = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2,
            .pNext = nullptr,
            .memoryProperties = {}
        };

        VkImageCreateInfo colorImageInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = surfaceFormat.format,
            .extent = {
                .width = imageExtent.width,
                .height = imageExtent.height,
                .depth = 1
            },
            .mipLevels = 1,
            .arrayLayers = 1,
            .samples = msaaSamples,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0,
            .pQueueFamilyIndices = nullptr,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
        };
    
        result = vkCreateImage(device, &colorImageInfo, nullptr, colorImage);
        assert(result == VK_SUCCESS);

        VkImageMemoryRequirementsInfo2 imageRequirementsInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2,
            .pNext = nullptr,
            .image = *colorImage
        };

        vkGetImageMemoryRequirements2(device, &imageRequirementsInfo, &memoryRequirements);
    
        vkGetPhysicalDeviceMemoryProperties2(physicalDevice, &memoryProperties);

        uint32_t memoryIndex = UINT32_MAX;
        for (uint32_t i = 0; i < memoryProperties.memoryProperties.memoryTypeCount; ++i) {
            if (!(memoryRequirements.memoryRequirements.memoryTypeBits & (1u << i)))
                continue;
            if (memoryProperties.memoryProperties.memoryTypes[i].propertyFlags &
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
                memoryIndex = i;
                break;
            }
        }
        assert(memoryIndex != UINT32_MAX);
    
        VkMemoryAllocateInfo allocateInfo = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext = nullptr,
            .allocationSize = memoryRequirements.memoryRequirements.size,
            .memoryTypeIndex = memoryIndex
        };
    
        result = vkAllocateMemory(device, &allocateInfo, nullptr, colorImageMemory);
        assert(result == VK_SUCCESS);

        VkBindImageMemoryInfo bindImageMemoryInfo = {
            .sType = VK_STRUCTURE_TYPE_BIND_IMAGE_MEMORY_INFO,
            .pNext = nullptr,
            .image = *colorImage,
            .memory = *colorImageMemory,
            .memoryOffset = 0,
        };
        result = vkBindImageMemory2(device, 1, &bindImageMemoryInfo);
        assert(result == VK_SUCCESS);

        VkImageViewCreateInfo imageViewInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .image = VK_NULL_HANDLE,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = surfaceFormat.format,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_R,
                .g = VK_COMPONENT_SWIZZLE_G,
                .b = VK_COMPONENT_SWIZZLE_B,
                .a = VK_COMPONENT_SWIZZLE_A
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };
        imageViewInfo.image = *colorImage;
        result = vkCreateImageView(device, &imageViewInfo, nullptr, colorImageView);
        assert(result == VK_SUCCESS);
    }
#endif
#endif
