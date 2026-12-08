#ifndef L_PHYSICAL_DEVICE_H_
#define L_PHYSICAL_DEVICE_H_

#if defined(PHYSICAL_DEVICE_IMPLEMENTATION)
    typedef struct QueueTask {
	VkResult result;
	Vulkan *vulkan;
	PhysicalDevice *physicalDevice;
    } QueueTask;

    void *findQueueFamily(void *arg);
    int pickPhysicalDevice(Context *context) 
    {
	Vulkan *vulkan = context->vulkan;
	PhysicalDevice *physicalDevice = context->physicalDevice;

	const char *const requiredExtensions[] = { "VK_KHR_swapchain" };
	physicalDevice->extensionCount = sizeof(requiredExtensions) / sizeof(*requiredExtensions);

	physicalDevice->extensions = malloc(sizeof(*physicalDevice->extensions) * physicalDevice->extensionCount);
	if (!physicalDevice->extensions) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	for (size_t i = 0; i < physicalDevice->extensionCount; ++i) {
	    physicalDevice->extensions[i] = strdup(requiredExtensions[i]);
	    if (!physicalDevice->extensions[i]) {
		vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
		logMessage(POP_ERROR, "Failed to malloc memory\n");
		goto clean;
	    }
	}
	uint32_t physicalDeviceCount;
	VkPhysicalDevice *physicalDevices = nullptr;    
	vulkan->result = vkEnumeratePhysicalDevices(vulkan->instance, &physicalDeviceCount, nullptr);
	if (vulkan->result != VK_SUCCESS || physicalDeviceCount == 0) {
	    if (vulkan->result == VK_SUCCESS) vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(POP_ERROR, "Physical Device not found\n");
	    goto clean;
	}
	
	physicalDevices = malloc(sizeof(*physicalDevices) * physicalDeviceCount);
	if (!physicalDevices) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumeratePhysicalDevices(vulkan->instance, &physicalDeviceCount, physicalDevices);
	if (vulkan->result != VK_SUCCESS || physicalDeviceCount == 0) {
	    if (vulkan->result == VK_SUCCESS) vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(POP_ERROR, "Physical Device not found\n");
	    goto clean;
	}
	
	VkPhysicalDeviceProperties physicalDeviceProperties;
	bool found = false;
	for (uint32_t i = 0; i < physicalDeviceCount; ++i) {
	    vkGetPhysicalDeviceProperties(physicalDevices[i], &physicalDeviceProperties);
	    logMessage(POP_INFO, "Available GPU: [%s]\n", physicalDeviceProperties.deviceName);
	    if (!found && physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
		vulkan->physicalDevice = physicalDevices[i];
		found = true;
	    }
	}
	if (vulkan->physicalDevice == VK_NULL_HANDLE ) {	
	    vulkan->physicalDevice = physicalDevices[0];
	}
	vkGetPhysicalDeviceProperties(vulkan->physicalDevice, &physicalDeviceProperties);
	logMessage(POP_INFO, "Selected GPU: [%s]\n", physicalDeviceProperties.deviceName);

	QueueTask queueTask = {
	    .vulkan = vulkan,
	    .physicalDevice = physicalDevice,
	};
	pthread_t queueThread;
	bool threadCreated = false;
	bool joined = false;

	if (pthread_create(&queueThread, nullptr, findQueueFamily, &queueTask) != 0) {
	    vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(POP_ERROR, "Failed to create queue thread\n");
	    goto clean;
	}
	threadCreated = true;
	
	const VkSampleCountFlagBits sampleCounts[] = {
	    VK_SAMPLE_COUNT_64_BIT,
	    VK_SAMPLE_COUNT_32_BIT,
	    VK_SAMPLE_COUNT_16_BIT,
	    VK_SAMPLE_COUNT_8_BIT,
	    VK_SAMPLE_COUNT_4_BIT,
	    VK_SAMPLE_COUNT_2_BIT,
	    VK_SAMPLE_COUNT_1_BIT
	};
	VkSampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts &
	    physicalDeviceProperties.limits.framebufferDepthSampleCounts;
	
	for (size_t i = 0; i < sizeof(sampleCounts) / sizeof(*sampleCounts); ++i) {
	    if (counts & sampleCounts[i]) {
		physicalDevice->msaaSamples = sampleCounts[i];
		break;
	    }
	}
	logMessage(POP_INFO, "Selected MSAA [x%u] samples\n", physicalDevice->msaaSamples);
	
	uint32_t extensionPropertyCount;
	VkExtensionProperties *extensionProperties = nullptr;
	vulkan->result = vkEnumerateDeviceExtensionProperties(vulkan->physicalDevice, nullptr, &extensionPropertyCount, nullptr);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to enumerate device extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	extensionProperties = malloc(sizeof(*extensionProperties) * extensionPropertyCount);
	if (!extensionProperties) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumerateDeviceExtensionProperties(vulkan->physicalDevice, nullptr, &extensionPropertyCount, extensionProperties);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to enumerate device extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	// * =====================================================================
	
	// * =====================================================================
	for (size_t i = 0; i < physicalDevice->extensionCount; ++i) {
	    bool found = false;
	    for (uint32_t j = 0; j < extensionPropertyCount; ++j) {
		if (strcmp(extensionProperties[j].extensionName, requiredExtensions[i]) == 0) {
		    logMessage(POP_INFO, "Enabled Device extension: [%s]\n", requiredExtensions[i]);
		    found = true;
		    break;
		}
	    }
	    if (!found) {
		vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
		logMessage(POP_ERROR, "Required physical device extension not supported: [%s]\n", requiredExtensions[i]);
		goto clean;
	    }
	}
	
	if ((pthread_join(queueThread, nullptr)) != 0) {
	    vulkan->result = VK_ERROR_INITIALIZATION_FAILED; 
	    logMessage(POP_ERROR, "Failed to join queue thread\n");
	    goto clean;
	}
	joined = true;
	if (queueTask.result != VK_SUCCESS) {
	    vulkan->result = queueTask.result;
	    logMessage(POP_ERROR, "Graphics queue not supported [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
 clean:
	/* for (size_t i = 0; i < 10; ++i) { */
	/*     Node *current = hashTables[i].items; */
	/*     while (current != nullptr) { */
	/* 	Node *next = current->next; */
	/* 	free(current); */
	/* 	current = next; */
	/*     } */
	/* } */
	if (threadCreated && !joined) pthread_join(queueThread, nullptr);
	free(extensionProperties);
	free(physicalDevices);
	return vulkan->result;
    }

    void *findQueueFamily(void *arg) 
    {
	QueueTask *queueTask = (QueueTask *)arg;
	Vulkan *vulkan = queueTask->vulkan;
	PhysicalDevice *physicalDevice = queueTask->physicalDevice;
	VkResult threadResult = queueTask->result;

	uint32_t queueFamilyPropertyCount;
	VkQueueFamilyProperties *queueFamilyProperties = nullptr;

	vkGetPhysicalDeviceQueueFamilyProperties(vulkan->physicalDevice, &queueFamilyPropertyCount, nullptr);
	queueFamilyProperties = malloc(sizeof(*queueFamilyProperties) * queueFamilyPropertyCount);
	if (!queueFamilyProperties) {
	    threadResult = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vkGetPhysicalDeviceQueueFamilyProperties(vulkan->physicalDevice, &queueFamilyPropertyCount, queueFamilyProperties);
	bool supportGraphics = false;
	for (uint32_t i = 0; i < queueFamilyPropertyCount; ++i) {
	    if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
		physicalDevice->graphicsIndex = i;
		supportGraphics = true;
		break;
	    }
	}
	if (!supportGraphics) {
	    threadResult = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(POP_ERROR, "Graphics queue not supported\n");
	    goto clean;
	}
 clean:
	free(queueFamilyProperties);    
	queueTask->result = threadResult; 
	return nullptr;
    }
#endif
    
#endif
