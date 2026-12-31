#ifndef L_BUFFER_H_
#define L_BUFFER_H_

#include "common.h"

typedef struct BufferProperties {
    VkBuffer *buffer;
    VkDeviceMemory *bufferMemory;
    VkDeviceSize size;
    VkBufferUsageFlags usage;
    VkMemoryPropertyFlags properties;
} BufferProperties;

void createBuffer(Vulkan *vulkan, BufferProperties *bufferProperties);

#if defined(BUFFER_IMPLEMENTATION)
    void createBuffer(Vulkan *vulkan, BufferProperties *bufferProperties)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->physicalDevice) physicalDevice = vulkan->physicalDevice;
        
        /* =================================================================================== */
        
        typeof(bufferProperties->buffer) buffer = bufferProperties->buffer;
        typeof(bufferProperties->bufferMemory) bufferMemory = bufferProperties->bufferMemory;

        typeof(bufferProperties->size) size = bufferProperties->size;
        typeof(bufferProperties->properties) properties = bufferProperties->properties;
        typeof(bufferProperties->usage) usage = bufferProperties->usage;
        
        /* =================================================================================== */

        VkBufferCreateInfo bufferInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .size = size,
            .usage = usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0,
            .pQueueFamilyIndices = nullptr
        };

        result = vkCreateBuffer(device, &bufferInfo, nullptr, buffer);
        assert(result == VK_SUCCESS);
    
        VkBufferMemoryRequirementsInfo2 bufferMemoryRequirementsInfo = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2,
            .pNext = nullptr,
            .buffer = *buffer
        };

        VkMemoryRequirements2 memoryRequirements = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
            .pNext = nullptr,
            .memoryRequirements = {}
        };
        vkGetBufferMemoryRequirements2(device, &bufferMemoryRequirementsInfo, &memoryRequirements);

        VkPhysicalDeviceMemoryProperties2 memoryProperties = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2,
            .pNext = nullptr,
            .memoryProperties = {}
        };
        vkGetPhysicalDeviceMemoryProperties2(physicalDevice, &memoryProperties);

        uint32_t memoryIndex = UINT32_MAX;

        for (uint32_t i = 0; i < memoryProperties.memoryProperties.memoryTypeCount; ++i) {
            uint32_t memoryTypeBits = memoryRequirements.memoryRequirements.memoryTypeBits;
            if (!( memoryTypeBits & (1u << i)))
                continue;
            VkMemoryPropertyFlags flags = memoryProperties.memoryProperties.memoryTypes[i].propertyFlags;
            if ((flags & (properties)) != properties)
                continue;
            memoryIndex = i;
            break;
        }
        assert(memoryIndex != UINT32_MAX);
    
        VkMemoryAllocateInfo memoryAllocateInfo = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .pNext = nullptr,
            .allocationSize = memoryRequirements.memoryRequirements.size,
            .memoryTypeIndex = memoryIndex
        };
    
        result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, bufferMemory);
        assert(result == VK_SUCCESS);
    
        VkBindBufferMemoryInfo bindBufferMemoryInfo = {
            .sType = VK_STRUCTURE_TYPE_BIND_BUFFER_MEMORY_INFO,
            .pNext = nullptr,
            .buffer = *buffer,
            .memory = *bufferMemory,
            .memoryOffset = 0
        };
        result = vkBindBufferMemory2(device, 1, &bindBufferMemoryInfo);
        assert(result == VK_SUCCESS);
    }
#endif
#endif
