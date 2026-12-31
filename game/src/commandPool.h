#ifndef L_COMMAND_POOL_H_
#define L_COMMAND_POOL_H_

#include "common.h"

void createCommandPool(Vulkan *vulkan);

#if defined(COMMAND_POOL_IMPLEMENTATION)
    void createCommandPool(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->graphicsQueueIndex) graphicsQueueIndex = vulkan->graphicsQueueIndex;
        
        /* =================================================================================== */
        
        typeof(vulkan->commandPool) *commandPool = &vulkan->commandPool;
        typeof(vulkan->commandBuffers) *commandBuffers = &vulkan->commandBuffers;

        /* =================================================================================== */
    
        VkCommandPoolCreateInfo commandPoolInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .pNext = nullptr,
            .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
            .queueFamilyIndex = graphicsQueueIndex
        };
        result = vkCreateCommandPool(device, &commandPoolInfo, nullptr, commandPool);
        assert(result == VK_SUCCESS);
    
        *commandBuffers = malloc(sizeof(*commandBuffers) * FRAMES_IN_FLIGHT);
        assert(commandBuffers);
        VkCommandBufferAllocateInfo commandBufferInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .pNext = nullptr,
            .commandPool = *commandPool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = FRAMES_IN_FLIGHT,
        };
        result = vkAllocateCommandBuffers(device, &commandBufferInfo, *commandBuffers);
        assert(result == VK_SUCCESS);
    }
#endif
#endif
