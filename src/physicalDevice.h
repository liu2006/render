#ifndef M_PHYSICAL_DEVICE_H_
#define M_PHYSICAL_DEVICE_H_

#if defined(PHYSICAL_DEVICE_IMPLEMENTATION)
    typedef struct Node {
	uint32_t key;
	const char *value;
	struct Node *next;
    } Node;

    typedef struct HashTable {
	Node *items;
	size_t count;
	size_t capacity;
    } HashTable;

    uint32_t hash(const char *value) {
	uint32_t key = 2166136261u;
	for (size_t i = 0, length = strlen(value); i < length; ++i) {
	    key ^= (unsigned char)value[i];
            key *= 16777619u;
	}
	return key;
    }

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
	    logMessage(LOG_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	for (size_t i = 0; i < physicalDevice->extensionCount; ++i) {
	    physicalDevice->extensions[i] = strdup(requiredExtensions[i]);
	    if (!physicalDevice->extensions[i]) {
		vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
		logMessage(LOG_ERROR, "Failed to malloc memory\n");
		goto clean;
	    }
	}
	uint32_t physicalDeviceCount;
	VkPhysicalDevice *physicalDevices = NULL;    
	vulkan->result = vkEnumeratePhysicalDevices(vulkan->instance, &physicalDeviceCount, NULL);
	if (vulkan->result != VK_SUCCESS || physicalDeviceCount == 0) {
	    if (vulkan->result == VK_SUCCESS) vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(LOG_ERROR, "Physical Device not found\n");
	    goto clean;
	}
	
	physicalDevices = malloc(sizeof(*physicalDevices) * physicalDeviceCount);
	if (!physicalDevices) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(LOG_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumeratePhysicalDevices(vulkan->instance, &physicalDeviceCount, physicalDevices);
	if (vulkan->result != VK_SUCCESS || physicalDeviceCount == 0) {
	    if (vulkan->result == VK_SUCCESS) vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(LOG_ERROR, "Physical Device not found\n");
	    goto clean;
	}
	
	VkPhysicalDeviceProperties physicalDeviceProperties;
	bool found = false;
	for (uint32_t i = 0; i < physicalDeviceCount; ++i) {
	    vkGetPhysicalDeviceProperties(physicalDevices[i], &physicalDeviceProperties);
	    logMessage(LOG_INFO, "Available GPU: [%s]\n", physicalDeviceProperties.deviceName);
	    if (!found && physicalDeviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
		vulkan->physicalDevice = physicalDevices[i];
		found = true;
	    }
	}
	if (vulkan->physicalDevice == VK_NULL_HANDLE ) {	
	    vulkan->physicalDevice = physicalDevices[0];
	}
	vkGetPhysicalDeviceProperties(vulkan->physicalDevice, &physicalDeviceProperties);
	logMessage(LOG_INFO, "Selected GPU: [%s]\n", physicalDeviceProperties.deviceName);

	QueueTask queueTask = {
	    .vulkan = vulkan,
	    .physicalDevice = physicalDevice,
	};
	pthread_t queueThread;
	bool threadCreated = false;
	bool joined = false;

	if (pthread_create(&queueThread, NULL, findQueueFamily, &queueTask) != 0) {
	    vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(LOG_ERROR, "Failed to create queue thread\n");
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
	logMessage(LOG_INFO, "Selected MSAA [x%u] samples\n", physicalDevice->msaaSamples);
	
	uint32_t extensionPropertyCount;
	VkExtensionProperties *extensionProperties = NULL;
	vulkan->result = vkEnumerateDeviceExtensionProperties(vulkan->physicalDevice, NULL, &extensionPropertyCount, NULL);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to enumerate device extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	extensionProperties = malloc(sizeof(*extensionProperties) * extensionPropertyCount);
	if (!extensionProperties) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(LOG_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumerateDeviceExtensionProperties(vulkan->physicalDevice, NULL, &extensionPropertyCount, extensionProperties);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to enumerate device extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	// * =====================================================================

	struct timespec startTime;
	clock_gettime(CLOCK_MONOTONIC, &startTime);
	HashTable hashTables[26] = {0};
	
	for (size_t i = 0; i < extensionPropertyCount; ++i) {
	    Node *tempHash = malloc(sizeof(*tempHash));
	    if (!tempHash) {
		vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
		logMessage(LOG_ERROR, "Failed to malloc memory\n");
		goto clean;
	    }
	    tempHash->key = hash(extensionProperties[i].extensionName);
	    tempHash->value = extensionProperties[i].extensionName;
	    tempHash->next = NULL;
	    uint32_t index = tempHash->key % 26;

	    if (hashTables[index].items == NULL) {
		hashTables[index].items = tempHash;
	    } else if (tempHash->key < hashTables[index].items->key) {
		tempHash->next = hashTables[index].items;
		hashTables[index].items = tempHash;
	    } else {
		for (Node *current = hashTables[index].items; current != NULL; current = current->next) {
		    if (current->next == NULL) {
			current->next = tempHash;
			break;
		    }
		    if (tempHash->key < current->next->key) {
			tempHash->next = current->next;
			current->next = tempHash;
			break;
		    }
		}
	    }
	}
	/* FILE *file = fopen("extensions.txt", "w"); */
	/* if (!file) { */
	/*     vulkan->result = VK_ERROR_UNKNOWN; */
	/*     logMessage(LOG_ERROR, "Failed to open file\n"); */
	/*     goto clean; */
	/* } */
	/* for (size_t i = 0; i < 26; ++i) { */
	/*     if (hashTables[i].items == NULL) */
	/* 	continue; */
	/*     fprintf(file, "Bucket %c:\n", hashTables[i].items->key % 26 + 'A'); */
	/*     for (Node *current = hashTables[i].items; current != NULL; current = current->next) { */
	/* 	fprintf(file, "%#.8x -> %s\n", current->key, current->value); */
	/*     } */
	/*     fputc('\n', file); */
	/* } */
	
	for (size_t i = 0; i < physicalDevice->extensionCount; ++i) {
	    uint32_t key = hash(requiredExtensions[i]);
	    size_t index = key % 26;
	    bool found = false;
	    for (Node *current = hashTables[index].items; current != NULL && current->key <= key; current = current->next) {
		if (key == current->key && strcmp(requiredExtensions[i], current->value) == 0) {
		    found = true;
		    logMessage(LOG_INFO, "Enabled device extension: [%s]\n", current->value);
		    break;
		}
	    }
	    if (!found) {
		vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
		logMessage(LOG_ERROR, "Required device extension not supported: [%s]\n", requiredExtensions[i]);
		goto clean;
	    }

	}
	struct timespec currentTime;
	clock_gettime(CLOCK_MONOTONIC, &currentTime);
	double elapsed = currentTime.tv_sec - startTime.tv_sec + (currentTime.tv_nsec - startTime.tv_nsec) * 1e-9;
	printf("run time: %f\n", elapsed);
	// * =====================================================================
	/* struct timespec startTime, currentTime; */
	/* clock_gettime(CLOCK_MONOTONIC, &startTime); */
	/* for (size_t i = 0; i < physicalDevice->extensionCount; ++i) { */
	/*     bool found = false; */
	/*     for (uint32_t j = 0; j < extensionPropertyCount; ++j) { */
	/* 	if (strcmp(extensionProperties[j].extensionName, requiredExtensions[i]) == 0) { */
	/* 	    logMessage(LOG_INFO, "Enabled Device extension: [%s]\n", requiredExtensions[i]); */
	/* 	    found = true; */
	/* 	    break; */
	/* 	} */
	/*     } */
	/*     if (!found) { */
	/* 	vulkan->result = VK_ERROR_INITIALIZATION_FAILED; */
	/* 	logMessage(LOG_ERROR, "Required physical device extension not supported: [%s]\n", requiredExtensions[i]); */
	/* 	goto clean; */
	/*     } */
	/* } */
	/* clock_gettime(CLOCK_MONOTONIC, &currentTime); */
	/* double elapsed = currentTime.tv_sec - startTime.tv_sec + (currentTime.tv_nsec - startTime.tv_nsec) * 1e-9f; */
	/* printf("run time: %.12f\n", elapsed); */
	
	if ((pthread_join(queueThread, NULL)) != 0) {
	    vulkan->result = VK_ERROR_INITIALIZATION_FAILED; 
	    logMessage(LOG_ERROR, "Failed to join queue thread\n");
	    goto clean;
	}
	joined = true;
	if (queueTask.result != VK_SUCCESS) {
	    vulkan->result = queueTask.result;
	    logMessage(LOG_ERROR, "Graphics queue not supported [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
 clean:
	/* for (size_t i = 0; i < 10; ++i) { */
	/*     Node *current = hashTables[i].items; */
	/*     while (current != NULL) { */
	/* 	Node *next = current->next; */
	/* 	free(current); */
	/* 	current = next; */
	/*     } */
	/* } */
	if (threadCreated && !joined) pthread_join(queueThread, NULL);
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
	VkQueueFamilyProperties *queueFamilyProperties = NULL;

	vkGetPhysicalDeviceQueueFamilyProperties(vulkan->physicalDevice, &queueFamilyPropertyCount, NULL);
	queueFamilyProperties = malloc(sizeof(*queueFamilyProperties) * queueFamilyPropertyCount);
	if (!queueFamilyProperties) {
	    threadResult = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(LOG_ERROR, "Failed to malloc memory\n");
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
	    logMessage(LOG_ERROR, "Graphics queue not supported\n");
	    goto clean;
	}
 clean:
	free(queueFamilyProperties);    
	queueTask->result = threadResult; 
	return NULL;
    }
#endif
    
#endif
