#ifndef L_CLEANUP_H_
#define L_CLEANUP_H_

#include "common.h"

void cleanup(Vulkan *vulkan);

#if defined(CLEANUP_IMPLEMENTATION)
    void cleanup(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS; 
        typeof(vulkan->window) *window = &vulkan->window;
        typeof(vulkan->instance) *instance = &vulkan->instance;
        typeof(vulkan->surface) *surface = &vulkan->surface;
        typeof(vulkan->device) *device = &vulkan->device;
        typeof(vulkan->swapChain) *swapChain = &vulkan->swapChain;
        typeof(vulkan->imageCount) *imageCount = &vulkan->imageCount;
        typeof(vulkan->images) *images = &vulkan->images;
        typeof(vulkan->imageViews) *imageViews = &vulkan->imageViews;
        typeof(vulkan->colorImage) *colorImage = &vulkan->colorImage;
        typeof(vulkan->colorImageView) *colorImageView = &vulkan->colorImageView;
        typeof(vulkan->colorImageMemory) *colorImageMemory = &vulkan->colorImageMemory;
        typeof(vulkan->commandPool) *commandPool = &vulkan->commandPool;
        typeof(vulkan->commandBuffers) *commandBuffers = &vulkan->commandBuffers;
        typeof(vulkan->vertexBuffer) *vertexBuffer = &vulkan->vertexBuffer;
        typeof(vulkan->vertexBufferMemory) *vertexBufferMemory = &vulkan->vertexBufferMemory;
        typeof(vulkan->graphicsPipeline) *graphicsPipeline = &vulkan->graphicsPipeline;
        typeof(vulkan->pipelineLayout) *pipelineLayout = &vulkan->pipelineLayout;
        typeof(vulkan->shaderModule) *shaderModule = &vulkan->shaderModule;
        typeof(vulkan->fences) *fences = &vulkan->fences;
        typeof(vulkan->presentSemaphores) *presentSemaphores = &vulkan->presentSemaphores;
        typeof(vulkan->renderSemaphores) *renderSemaphores = &vulkan->renderSemaphores;

        /* =================================================================================== */

        result = vkDeviceWaitIdle(*device);
        assert(result == VK_SUCCESS);
    
        /* =================================================================================== */

        for (uint32_t i = 0; i < *imageCount; ++i) {
            vkDestroySemaphore(*device, (*renderSemaphores)[i], nullptr);
        }
        for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) {
            vkDestroySemaphore(*device, (*presentSemaphores)[i], nullptr);
            vkDestroyFence(*device, (*fences)[i], nullptr);
        }

        vkDestroyPipeline(*device, *graphicsPipeline, nullptr);
        vkDestroyPipelineLayout(*device, *pipelineLayout, nullptr);
        vkDestroyShaderModule(*device, *shaderModule, nullptr);

        vkDestroyBuffer(*device, *vertexBuffer, nullptr);
        vkFreeMemory(*device, *vertexBufferMemory, nullptr);

        vkFreeCommandBuffers(*device, *commandPool, FRAMES_IN_FLIGHT, *commandBuffers);
        free((void *)(*commandBuffers));
        vkDestroyCommandPool(*device, *commandPool, nullptr);
    
        vkDestroyImageView(*device, *colorImageView, nullptr);
        vkDestroyImage(*device, *colorImage, nullptr);
        vkFreeMemory(*device, *colorImageMemory, nullptr);
    
        for (uint32_t i = 0; i < *imageCount; ++i) {
            vkDestroyImageView(*device, (*imageViews)[i], nullptr);
        }
        free((void *)(*imageViews));
    
        free((void *)(*images));
        vkDestroySwapchainKHR(*device, *swapChain, nullptr);
    
        vkDestroyDevice(*device, nullptr);
        vkDestroySurfaceKHR(*instance, *surface, nullptr);
        vkDestroyInstance(*instance, nullptr);
        glfwDestroyWindow(*window);
        glfwTerminate();
    }
#endif
#endif
