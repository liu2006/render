#ifndef L_SEMAPHORES_H_
#define L_SEMAPHORES_H_

#include "common.h"
void createSemaphores(Vulkan *vulkan);

#if defined(SEMAPHORES_IMPLEMENTATION)
    void createSemaphores(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->imageCount) imageCount = vulkan->imageCount;
        
        /* =================================================================================== */
        
        typeof(vulkan->fences) *fences = &vulkan->fences;
        typeof(vulkan->presentSemaphores) *presentSemaphores = &vulkan->presentSemaphores;
        typeof(vulkan->renderSemaphores) *renderSemaphores = &vulkan->renderSemaphores;

        /* =================================================================================== */

        *fences = malloc(sizeof(**fences) * FRAMES_IN_FLIGHT);
        *presentSemaphores = malloc(sizeof(**presentSemaphores) * FRAMES_IN_FLIGHT);
        *renderSemaphores = malloc(sizeof(**renderSemaphores) * imageCount);
        
        VkFenceCreateInfo fenceInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .pNext = nullptr,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT
        };
    
        VkSemaphoreCreateInfo semaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0
        };
        for (uint32_t i = 0; i < imageCount; ++i) {
            result = vkCreateSemaphore(device, &semaphoreInfo, nullptr, &(*renderSemaphores)[i]);
            assert(result == VK_SUCCESS);
        }
        for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) {
            result = vkCreateFence(device, &fenceInfo, nullptr, &(*fences)[i]);
            assert(result == VK_SUCCESS);
        
            result = vkCreateSemaphore(device, &semaphoreInfo, nullptr, &(*presentSemaphores)[i]);
            assert(result == VK_SUCCESS);
        }
    }
#endif
#endif
