#ifndef L_COMMAND_POOL_H_
#define L_COMMAND_POOL_H_

#if defined(COMMAND_POOL_IMPLEMENTATION)
    int createCommandPool(Context *context) 
    {
	Vulkan *vulkan = context->vulkan;
	PhysicalDevice *physicalDevice = context->physicalDevice;
	
	const VkCommandPoolCreateInfo commandPoolInfo = {
	    .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
	    .queueFamilyIndex = physicalDevice->graphicsIndex
	};
	vulkan->result = vkCreateCommandPool(vulkan->device, &commandPoolInfo, nullptr, &vulkan->commandPool);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create command pool [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
	logMessage(POP_INFO, "Command pool created\n");
 clean:	
	return vulkan->result;
    }
#endif

#endif
