#ifndef L_VERTEX_BUFFER_H_
#define L_VERTEX_BUFFER_H_

#include "common.h"
void createVertexBuffer(Vulkan *vulkan);

#if defined(VERTEX_BUFFER_IMPLEMENTATION)
    void createVertexBuffer(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->commandPool) commandPool = vulkan->commandPool;
        typeof(vulkan->graphicsQueue) graphicsQueue = vulkan->graphicsQueue;
        
        /* =================================================================================== */
        
        typeof(vulkan->vertexBuffer) *vertexBuffer = &vulkan->vertexBuffer;
        typeof(vulkan->vertexBufferMemory) *vertexBufferMemory = &vulkan->vertexBufferMemory;
    
        VkBuffer stagingBuffer = VK_NULL_HANDLE;
        VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    
        /* =================================================================================== */
    
        BufferProperties bufferProperties = {
            .buffer = &stagingBuffer,
            .bufferMemory = &stagingBufferMemory,
            .size = sizeof(vertices),
            .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        };
        createBuffer(vulkan, &bufferProperties);
    
        VkMemoryMapInfo stagingMemoryMapInfo = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO,
            .pNext = nullptr,
            .flags = 0,
            .memory = stagingBufferMemory,
            .offset = 0,
            .size = sizeof(vertices)
        };
    
        void *data = nullptr;
        result = vkMapMemory2(device, &stagingMemoryMapInfo, &data);
        assert(result == VK_SUCCESS);

        memcpy(data, vertices, sizeof(vertices));
    
        VkMemoryUnmapInfo stagingMemoryUnmapInfo = {
            .sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO,
            .pNext = nullptr,
            .flags = 0,
            .memory = stagingBufferMemory,
        };
        result = vkUnmapMemory2(device, &stagingMemoryUnmapInfo);
        assert(result == VK_SUCCESS);

        /* =================================================================================== */
    
        VkCommandBuffer commandCopyBuffer = VK_NULL_HANDLE;

        bufferProperties = (BufferProperties){
            .buffer = vertexBuffer,
            .bufferMemory = vertexBufferMemory,
            .size = sizeof(vertices),
            .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
        };
        
        createBuffer(vulkan, &bufferProperties);

        VkCommandBufferAllocateInfo commandCopyBufferInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .pNext = nullptr,
            .commandPool = commandPool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1
        };
    
        result = vkAllocateCommandBuffers(device, &commandCopyBufferInfo, &commandCopyBuffer);
        assert(result == VK_SUCCESS);
    
        VkCommandBufferBeginInfo commandBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .pNext = nullptr,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
            .pInheritanceInfo = nullptr,
        };

        result = vkBeginCommandBuffer(commandCopyBuffer, &commandBeginInfo);
        assert(result == VK_SUCCESS);

        VkBufferCopy2 bufferCopy = {
            .sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
            .pNext = nullptr,
            .srcOffset = 0,
            .dstOffset = 0,
            .size = sizeof(vertices)
        };
        VkCopyBufferInfo2 copyBufferInfo = {
            .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
            .pNext = nullptr,
            .srcBuffer = stagingBuffer,
            .dstBuffer = *vertexBuffer,
            .regionCount = 1,
            .pRegions = &bufferCopy
        };
        vkCmdCopyBuffer2(commandCopyBuffer, &copyBufferInfo);
        result = vkEndCommandBuffer(commandCopyBuffer);
        assert(result == VK_SUCCESS);

        VkCommandBufferSubmitInfo commandBufferSubmitInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .pNext = nullptr,
            .commandBuffer = commandCopyBuffer,
            .deviceMask = 0b00000001
        };

        VkSubmitInfo2 submitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .pNext = nullptr,
            .flags = 0,
            .waitSemaphoreInfoCount = 0,
            .pWaitSemaphoreInfos = nullptr,
            .commandBufferInfoCount = 1,
            .pCommandBufferInfos = &commandBufferSubmitInfo,
            .signalSemaphoreInfoCount = 0,
            .pSignalSemaphoreInfos = nullptr
        };
    
        VkFence copyBufferFence = VK_NULL_HANDLE;
        VkFenceCreateInfo fenceInfo = {
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0
        };
        result = vkCreateFence(device, &fenceInfo, nullptr, &copyBufferFence);
        assert(result == VK_SUCCESS);

        result = vkQueueSubmit2(graphicsQueue, 1, &submitInfo, copyBufferFence);
        assert(result == VK_SUCCESS);

        result = vkWaitForFences(device, 1, &copyBufferFence, VK_TRUE, UINT64_MAX);
        assert(result == VK_SUCCESS);

        vkDestroyFence(device, copyBufferFence, nullptr);
        vkDestroyBuffer(device, stagingBuffer, nullptr);
        vkFreeMemory(device, stagingBufferMemory, nullptr);
    }
#endif
#endif
