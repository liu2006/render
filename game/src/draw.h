#ifndef L_DRAW_H_
#define L_DRAW_H_

#include "common.h"

typedef struct BarrierProperties {
    VkImage *image;
    VkCommandBuffer *commandBuffer;    
    VkPipelineStageFlags2 srcStageMask;
    VkAccessFlags2 srcAccessMask;
    VkPipelineStageFlags2 dstStageMask;
    VkAccessFlags2 dstAccessMask;
    VkImageLayout oldLayout;
    VkImageLayout newLayout;            
} BarrierProperties;

void draw(Vulkan *vulkan, Context *context);
void transitionImageLayout(BarrierProperties *barrierProperties);

#if defined(DRAW_IMPLEMENTATION)
    void draw(Vulkan *vulkan, Context *context)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->swapChain) swapChain = vulkan->swapChain;
        typeof(vulkan->graphicsPipeline) graphicsPipeline = vulkan->graphicsPipeline;
        typeof(vulkan->vertexBuffer) vertexBuffer = vulkan->vertexBuffer;
        typeof(vulkan->graphicsQueue) graphicsQueue = vulkan->graphicsQueue;
        typeof(vulkan->fences) fences = vulkan->fences;
        typeof(vulkan->renderSemaphores) renderSemaphores = vulkan->renderSemaphores;
        typeof(vulkan->presentSemaphores) presentSemaphores = vulkan->presentSemaphores;
        typeof(vulkan->commandBuffers) commandBuffers = vulkan->commandBuffers;
        typeof(vulkan->images) images = vulkan->images;
        typeof(vulkan->imageViews) imageViews = vulkan->imageViews;
        typeof(vulkan->colorImage) colorImage = vulkan->colorImage;
        typeof(vulkan->colorImageView) colorImageView = vulkan->colorImageView;
        typeof(vulkan->imageExtent) imageExtent = vulkan->imageExtent;

        /* =================================================================================== */
    
        uint32_t frameIndex = 0;
        uint32_t imageIndex = 0;
        
        /* =================================================================================== */
        
        result = vkWaitForFences(device, 1, &fences[frameIndex], VK_TRUE, UINT64_MAX);
        assert(result == VK_SUCCESS);
        
        /* =========================================== */

        VkAcquireNextImageInfoKHR acquireImageInfo = {
            .sType = VK_STRUCTURE_TYPE_ACQUIRE_NEXT_IMAGE_INFO_KHR,
            .pNext = nullptr,
            .swapchain = swapChain,
            .timeout = UINT64_MAX,
            .semaphore = presentSemaphores[frameIndex],
            .fence = VK_NULL_HANDLE,
            .deviceMask = 0b00000001
        };
        result = vkAcquireNextImage2KHR(device, &acquireImageInfo, &imageIndex);
        
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            recreateSwapChain(vulkan);
            return;
        }
        assert(result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR);
        
        /* =========================================== */
        
        result = vkResetCommandBuffer(commandBuffers[frameIndex], VK_COMMAND_BUFFER_RESET_RELEASE_RESOURCES_BIT);
        assert(result == VK_SUCCESS);

        /* =========================================== */

        VkCommandBufferBeginInfo commandBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .pNext = nullptr,
            .flags = 0,
            .pInheritanceInfo = nullptr
        };
        
        result = vkBeginCommandBuffer(commandBuffers[frameIndex], &commandBeginInfo);
        assert(result == VK_SUCCESS);

        /* =========================================== */
        
        BarrierProperties barrierProperties = {
            .image = &colorImage,
            .commandBuffer = &commandBuffers[frameIndex],    
            .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .srcAccessMask = VK_ACCESS_NONE,
            .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL           
        };
        transitionImageLayout(&barrierProperties);
        
        /* =========================================== */

         barrierProperties = (BarrierProperties){
            .image = &images[imageIndex],
            .commandBuffer = &commandBuffers[frameIndex],    
            .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .srcAccessMask = VK_ACCESS_NONE,
            .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL           
        };
        transitionImageLayout(&barrierProperties);
        
        /* =========================================== */

        VkRenderingAttachmentInfo renderingAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .pNext = nullptr,
            .imageView = colorImageView,
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT,
            .resolveImageView = imageViews[imageIndex],
            .resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .clearValue = {
                .color = {
                    .float32 = { 0.0f, 0.0f, 0.0f, 1.0f }
                },
            }
        };
        VkRenderingInfo renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .pNext = nullptr,
            .flags = 0,
            .renderArea = {
                .offset = {
                    .x = 0,
                    .y = 0
                },
                .extent = {
                    .width = imageExtent.width,
                    .height = imageExtent.height
                }
            },
            .layerCount = 1,
            .viewMask = 0,
            .colorAttachmentCount = 1,
            .pColorAttachments = &renderingAttachmentInfo,
            .pDepthAttachment = nullptr,
            .pStencilAttachment = nullptr,
        };
        
        vkCmdBeginRendering(commandBuffers[frameIndex], &renderingInfo);

        vkCmdBindPipeline(commandBuffers[frameIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

        VkDeviceSize offset = 0;
        VkDeviceSize size = sizeof(vertices);
        VkDeviceSize stride = sizeof(Vertex);
        vkCmdBindVertexBuffers2(commandBuffers[frameIndex], 0, 1, &vertexBuffer, &offset, &size, &stride);

        VkViewport viewport = {
            .x = 0,
            .y = 0,
            .width = imageExtent.width,
            .height = imageExtent.height,
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        
        vkCmdSetViewport(commandBuffers[frameIndex], 0, 1, &viewport);

        VkRect2D scissor = {
            .offset = {
                .x = 0,
                .y = 0
            },
            .extent = {
                .width = imageExtent.width,
                .height = imageExtent.height
            }
        };
        vkCmdSetScissor(commandBuffers[frameIndex], 0, 1, &scissor);

        vkCmdDraw(commandBuffers[frameIndex], 3, 1, 0, 0);
        
        vkCmdEndRendering(commandBuffers[frameIndex]);

        /* =========================================== */
        
        barrierProperties = (BarrierProperties){
            .image = &images[imageIndex],
            .commandBuffer = &commandBuffers[frameIndex],    
            .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_NONE,
            .dstAccessMask = VK_ACCESS_NONE,
            .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR           
        };
        transitionImageLayout(&barrierProperties);
        
        /* =========================================== */

        result = vkEndCommandBuffer(commandBuffers[frameIndex]);
        assert(result == VK_SUCCESS);

        VkSemaphoreSubmitInfo waitSemaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .pNext = nullptr,
            .semaphore = presentSemaphores[frameIndex],
            .value = 0,
            .stageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            .deviceIndex = 0
        };
        VkCommandBufferSubmitInfo commandBufferSubmitInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .pNext = nullptr,
            .commandBuffer = commandBuffers[frameIndex],
            .deviceMask = 0b00000001
        };
        VkSemaphoreSubmitInfo signalSemaphoreInfo = {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .pNext = nullptr,
            .semaphore = renderSemaphores[imageIndex],
            .value = 0,
            .stageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            .deviceIndex = 0
        };
        VkSubmitInfo2 submitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .pNext = nullptr,
            .flags = 0,
            .waitSemaphoreInfoCount = 1,
            .pWaitSemaphoreInfos = &waitSemaphoreInfo,
            .commandBufferInfoCount = 1,
            .pCommandBufferInfos = &commandBufferSubmitInfo,
            .signalSemaphoreInfoCount = 1,
            .pSignalSemaphoreInfos = &signalSemaphoreInfo
        };

        /* =========================================== */
        
        result = vkResetFences(device, 1, &fences[frameIndex]);
        assert(result == VK_SUCCESS);

        /* =========================================== */

        result = vkQueueSubmit2(graphicsQueue, 1, &submitInfo, fences[frameIndex]);
        assert(result == VK_SUCCESS);

        VkPresentInfoKHR presentInfo = {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .pNext = nullptr,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &renderSemaphores[imageIndex],
            .swapchainCount = 1,
            .pSwapchains = &swapChain,
            .pImageIndices = &imageIndex,
            .pResults = nullptr
        };
        result = vkQueuePresentKHR(graphicsQueue, &presentInfo);
        
        if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR || context->framebufferResized) {
            recreateSwapChain(vulkan);
            context->framebufferResized = false;
            return;
        }
        assert(result == VK_SUCCESS);
        
        /* =========================================== */
        frameIndex = (frameIndex + 1) % FRAMES_IN_FLIGHT;
    }

    void transitionImageLayout(BarrierProperties *barrierProperties)
    {
        typeof(barrierProperties->srcStageMask) srcStageMask = barrierProperties->srcStageMask;
        typeof(barrierProperties->srcAccessMask) srcAccessMask = barrierProperties->srcAccessMask;
        typeof(barrierProperties->dstStageMask) dstStageMask = barrierProperties->dstStageMask;
        typeof(barrierProperties->dstAccessMask) dstAccessMask = barrierProperties->dstAccessMask;
        typeof(barrierProperties->oldLayout) oldLayout = barrierProperties->oldLayout;
        typeof(barrierProperties->newLayout) newLayout = barrierProperties->newLayout;
        typeof(barrierProperties->image) image = barrierProperties->image;
        typeof(barrierProperties->commandBuffer) commandBuffer = barrierProperties->commandBuffer;
        
        VkImageMemoryBarrier2 barrier = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = srcStageMask,
            .srcAccessMask = srcAccessMask,
            .dstStageMask = dstStageMask,
            .dstAccessMask = dstAccessMask,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = *image,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };
        VkDependencyInfo dependencyInfo = {
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .pNext = nullptr,
            .dependencyFlags = 0,
            .memoryBarrierCount = 0,
            .pMemoryBarriers = nullptr,
            .bufferMemoryBarrierCount = 0,
            .pBufferMemoryBarriers = nullptr, 
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &barrier
        };
        vkCmdPipelineBarrier2(*commandBuffer, &dependencyInfo);
    }
#endif
#endif


