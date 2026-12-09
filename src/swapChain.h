#ifndef L_SWAP_CHAIN_H_
#define L_SWAP_CHAIN_H_

#if defined(SWAP_CHAIN_IMPLEMENTATION)
    int createSwapChain(Context *context) 
    {
	Glfw *glfw = context->glfw;
	Vulkan *vulkan = context->vulkan;
	PhysicalDevice *physicalDevice = context->physicalDevice;
	SwapChain *swapChain = context->swapChain;

	vulkan->result = glfwCreateWindowSurface(vulkan->instance, glfw->window, nullptr, &vulkan->surface);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create window surface [%d]\n", vulkan->result);
	    goto clean;
	}
	
	VkSurfaceCapabilitiesKHR surfaceCapabilities;
	vulkan->result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vulkan->physicalDevice, 
							     vulkan->surface, 
							     &surfaceCapabilities);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to get surface capabilities [%d]\n", vulkan->result);
	    goto clean;
	} 

	int width, height;
	glfwGetFramebufferSize(glfw->window, &width, &height);
	swapChain->surfaceExtent.width = width;
	swapChain->surfaceExtent.height = height; 
	if (surfaceCapabilities.currentExtent.width != UINT32_MAX) {
	    swapChain->surfaceExtent = surfaceCapabilities.currentExtent;
	}
	swapChain->imageCount = 2;
	if (swapChain->imageCount < surfaceCapabilities.minImageCount) {
	    swapChain->imageCount = surfaceCapabilities.minImageCount;
	}

	uint32_t formatCount;
	vulkan->result = vkGetPhysicalDeviceSurfaceFormatsKHR(vulkan->physicalDevice, 
							      vulkan->surface,
							      &formatCount,
							      nullptr);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to get surface formats [%d]\n", vulkan->result);
	    goto clean;
	}
	VkSurfaceFormatKHR *formats = malloc(sizeof(*formats) * formatCount);
	if (!formats) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkGetPhysicalDeviceSurfaceFormatsKHR(vulkan->physicalDevice, 
							      vulkan->surface,
							      &formatCount, 
							      formats);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to get surface formats [%d]\n", vulkan->result);
	    goto clean;
	}
	for (uint32_t i = 0; i < formatCount; ++i) {
	    if (formats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
		formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
		swapChain->format = formats[i];
		break;
	    }
	}
	uint32_t presentModeCount;
	vulkan->result = vkGetPhysicalDeviceSurfacePresentModesKHR(vulkan->physicalDevice, 
								   vulkan->surface, 
								   &presentModeCount,
								   nullptr);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to get surface present modes [%d]\n", vulkan->result);
	    goto clean;
	}     
	VkPresentModeKHR *presentModes = malloc(sizeof(*presentModes) * presentModeCount);
	if (!presentModes) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkGetPhysicalDeviceSurfacePresentModesKHR(vulkan->physicalDevice, 
								   vulkan->surface, 
								   &presentModeCount,
								   presentModes);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to get surface present modes [%d]\n", vulkan->result);
	    goto clean;
	}
	uint32_t presentModeIndex;
	for (uint32_t i = 0; i < presentModeCount; ++i) {
	    if (presentModes[i] == VK_PRESENT_MODE_FIFO_KHR) {
		presentModeIndex = i;
		break;
	    } 
	}
	const VkSwapchainCreateInfoKHR swapChainInfo = {
	    .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
	    .pNext = nullptr,
	    .flags = 0,
	    .surface = vulkan->surface,
	    .minImageCount = swapChain->imageCount,
	    .imageFormat = swapChain->format.format,
	    .imageColorSpace = swapChain->format.colorSpace,
	    .imageExtent = swapChain->surfaceExtent,
	    .imageArrayLayers = 1,
	    .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
	    .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
	    .queueFamilyIndexCount = 0,
	    .pQueueFamilyIndices = nullptr,
	    .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
	    .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
	    .presentMode = presentModes[presentModeIndex],
	    .clipped = VK_TRUE,
	    .oldSwapchain = VK_NULL_HANDLE,
	};
	vulkan->result = vkCreateSwapchainKHR(vulkan->device, &swapChainInfo, nullptr, &vulkan->swapChain);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create swap chain [%d]\n", vulkan->result);
	    goto clean;
	}     
	logMessage(POP_INFO, "Swap chain created\n", vulkan->result);

	vulkan->images = malloc(sizeof(*vulkan->images) * swapChain->imageCount);
	vulkan->result = vkGetSwapchainImagesKHR(vulkan->device, vulkan->swapChain, &swapChain->imageCount, vulkan->images);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to get swap chain images [%d]\n", vulkan->result);
	    goto clean;
	}     
	VkImageViewCreateInfo imageViewInfo = { 
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .image = VK_NULL_HANDLE,
	    .viewType = VK_IMAGE_VIEW_TYPE_2D,
	    .format = swapChain->format.format,
	    .components = {
		.r = VK_COMPONENT_SWIZZLE_IDENTITY,
		.g = VK_COMPONENT_SWIZZLE_IDENTITY,
		.b = VK_COMPONENT_SWIZZLE_IDENTITY,
		.a = VK_COMPONENT_SWIZZLE_IDENTITY
	    },
	    .subresourceRange = { 
		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.baseMipLevel = 0,
		.levelCount = 1,
		.baseArrayLayer = 0,
		.layerCount = 1
	    }
	};
	vulkan->imageViews = malloc(sizeof(*vulkan->imageViews) * swapChain->imageCount);
	if (!vulkan->imageViews) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	for (uint32_t i = 0; i < swapChain->imageCount; ++i) {
	    imageViewInfo.image = vulkan->images[i]; 
	    vulkan->result = vkCreateImageView(vulkan->device, &imageViewInfo, nullptr, &vulkan->imageViews[i]);
	    if (vulkan->result != VK_SUCCESS) {
		logMessage(POP_ERROR, "Failed to create image view [%d]\n", vulkan->result); 
		goto clean;
	    }
	}
	const VkImageCreateInfo msaaImageInfo = {
	    .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .imageType = VK_IMAGE_TYPE_2D,
	    .format = swapChain->format.format,
	    .extent = { 
		.width = swapChain->surfaceExtent.width, 
		.height = swapChain->surfaceExtent.height,
		.depth = 1
	    },
	    .mipLevels = 1,
	    .arrayLayers = 1,
	    .samples = physicalDevice->msaaSamples,
	    .tiling = VK_IMAGE_TILING_OPTIMAL,
	    .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
	    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	    .queueFamilyIndexCount = 0,
	    .pQueueFamilyIndices = nullptr,
	    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};
    
	vulkan->result = vkCreateImage(vulkan->device, &msaaImageInfo, nullptr, &vulkan->msaaImage);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create msaa image [%d]\n", vulkan->result);
	    goto clean;
	}

	VkMemoryRequirements imageMemoryRequirements;
	vkGetImageMemoryRequirements(vulkan->device, vulkan->msaaImage,&imageMemoryRequirements);

	VkPhysicalDeviceMemoryProperties deviceMemoryProperties;
	vkGetPhysicalDeviceMemoryProperties(vulkan->physicalDevice, &deviceMemoryProperties);
	
	uint32_t memoryTypeIndex = UINT32_MAX;
	for (uint32_t i = 0; i < deviceMemoryProperties.memoryTypeCount; ++i) {
	    if (deviceMemoryProperties.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
		memoryTypeIndex = i;
		break;
	    }
	}
	if (memoryTypeIndex == UINT32_MAX) {
	    vulkan->result = VK_ERROR_FEATURE_NOT_PRESENT;
	    logMessage(POP_ERROR, "Failed to find a suitable memory type");
	    goto clean;
	}
	const VkMemoryAllocateInfo allocateInfo = {
	    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	    .pNext = nullptr,
	    .allocationSize = imageMemoryRequirements.size,
	    .memoryTypeIndex = memoryTypeIndex
	};    
	vulkan->result = vkAllocateMemory(vulkan->device, &allocateInfo, nullptr, &vulkan->msaaImageMemory);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to allocate memory for MSAA image [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = vkBindImageMemory(vulkan->device, vulkan->msaaImage, vulkan->msaaImageMemory, 0);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to bind memory for MSAA image [%d]\n", vulkan->result);
	    goto clean;
	}
	const VkImageViewCreateInfo msaaImageViewInfo = {
	    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .image = vulkan->msaaImage,
	    .viewType = VK_IMAGE_VIEW_TYPE_2D,
	    .format = swapChain->format.format,
	    .components = {
		.r = VK_COMPONENT_SWIZZLE_IDENTITY,
		.g = VK_COMPONENT_SWIZZLE_IDENTITY,
		.b = VK_COMPONENT_SWIZZLE_IDENTITY,
		.a = VK_COMPONENT_SWIZZLE_IDENTITY
	    },
	    .subresourceRange = { 
		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.baseMipLevel = 0,
		.levelCount = 1,
		.baseArrayLayer = 0,
		.layerCount = 1
	    }
	};
	vulkan->result = vkCreateImageView(vulkan->device, &msaaImageViewInfo, nullptr, &vulkan->msaaImageView);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create image view for MSAA [%d]", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
 clean:
	free(presentModes);
	free(formats);
	return vulkan->result; 
    } 
#endif

#endif
