#ifndef L_LOGICAL_DEVICE_H_
#define L_LOGICAL_DEVICE_H_

#if defined(LOGICAL_DEVICE_IMPLEMENTATION)
    int createLogicalDevice(Context *context)
    {
	Vulkan *vulkan = context->vulkan;
	PhysicalDevice *physicalDevice = context->physicalDevice;

	float queuePriority = 1.0f;
	const VkDeviceQueueCreateInfo queueInfo = {
	    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, 
	    .pNext = nullptr,
	    .flags = 0,
	    .queueFamilyIndex = physicalDevice->graphicsIndex,
	    .queueCount = 1,
	    .pQueuePriorities = &queuePriority
	};
	VkPhysicalDeviceExtendedDynamicStateFeaturesEXT dynamicState = {
	    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
	    .pNext = nullptr,
	    .extendedDynamicState = VK_TRUE
	};
	VkPhysicalDeviceVulkan13Features features13 = {
	    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
	    .pNext = &dynamicState,
	    .dynamicRendering = VK_TRUE,
	};
	VkPhysicalDeviceVulkan11Features features11 = {
	    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
	    .pNext = &features13,
	    .shaderDrawParameters = VK_TRUE,
	};    
	VkPhysicalDeviceFeatures2 features2 = {
	    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
	    .pNext = &features11,
	    .features = {
		.sampleRateShading = VK_TRUE
	    }
	};
	const VkDeviceCreateInfo deviceInfo = {
	    .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
	    .pNext = &features2,
	    .flags = 0,
	    .queueCreateInfoCount = 1,
	    .pQueueCreateInfos = &queueInfo,
	    .enabledLayerCount = 0,
	    .ppEnabledLayerNames = nullptr,
	    .enabledExtensionCount = physicalDevice->extensionCount,
	    .ppEnabledExtensionNames = (const char *const *)physicalDevice->extensions,
	    .pEnabledFeatures = nullptr
	};
    
	vulkan->result = vkCreateDevice(vulkan->physicalDevice, &deviceInfo, nullptr, &vulkan->device);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create logical device [%]\n", vulkan->result);
	    goto clean;
	}
	vkGetDeviceQueue(vulkan->device, physicalDevice->graphicsIndex, 0, &vulkan->graphicsQueue);
	vulkan->result = VK_SUCCESS;
	logMessage(POP_INFO, "Logical device created\n");
 clean:
	return vulkan->result;
    }
#endif
    
#endif
