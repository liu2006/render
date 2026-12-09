#ifndef L_CLEANUP_H_
#define L_CLEANUP_H_

#if defined(CLEANUP_IMPLEMENTATION)
    void cleanup(Context *context) {
	Glfw *glfw = context->glfw;
	Vulkan *vulkan = context->vulkan;
	SwapChain *swapChain = context->swapChain;
	PhysicalDevice *physicalDevice = context->physicalDevice;

	if (vkDeviceWaitIdle(vulkan->device) != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to wait for device idle\n");
	}
	
	vkDestroyPipeline(vulkan->device, vulkan->graphicsPipeline, nullptr);
	vkDestroyPipelineLayout(vulkan->device, vulkan->pipelineLayout, nullptr);
	vkDestroyShaderModule(vulkan->device, vulkan->shaderModule, nullptr);

	vkFreeMemory(vulkan->device, vulkan->indexBufferMemory, nullptr);
	vkDestroyBuffer(vulkan->device, vulkan->indexBuffer, nullptr);

	vkDestroyBuffer(vulkan->device, vulkan->vertexBuffer, nullptr);
	vkFreeMemory(vulkan->device, vulkan->vertexBufferMemory, nullptr);

	vkDestroyCommandPool(vulkan->device, vulkan->commandPool, nullptr);
	
	vkDestroyImageView(vulkan->device, vulkan->msaaImageView, nullptr);
	vkDestroyImage(vulkan->device, vulkan->msaaImage, nullptr);
	vkFreeMemory(vulkan->device, vulkan->msaaImageMemory, nullptr);
	for (uint32_t i = 0; i < swapChain->imageCount; ++i) {
	    vkDestroyImageView(vulkan->device, vulkan->imageViews[i], nullptr);
	}
	free(vulkan->imageViews);
	free(vulkan->images);
	
	vkDestroySwapchainKHR(vulkan->device, vulkan->swapChain, nullptr);
	vkDestroyDevice(vulkan->device, nullptr);
	vkDestroySurfaceKHR(vulkan->instance, vulkan->surface, nullptr);

	for (size_t i = 0; i < physicalDevice->extensionCount; ++i) {
	    free(physicalDevice->extensions[i]);
	}
	free(physicalDevice->extensions);
	
	vkDestroyInstance(vulkan->instance, nullptr);
	if (glfw->initialized) {
	    if (glfw->window) {
		glfwDestroyWindow(glfw->window);
	    }
	    glfwTerminate();
	}
    }
#endif

#endif
