#ifndef M_INSTANCE_H_
#define M_INSTANCE_H_

#if defined(INSTANCE_IMPLEMENTATION)
    typedef struct LayerTask {
	VkResult result;
	const char *const *layers;
	size_t layerCount;
    } LayerTask;

    void *enableLayers(void *arg);
    int createInstance(Renderer *renderer)
    {
	const char *const requiredLayers[] = { "VK_LAYER_KHRONOS_validation" };

	Vulkan *vulkan = renderer->vulkan;
	LayerTask layerTask = {
	    .layers = requiredLayers,
	    .layerCount = sizeof(requiredLayers) / sizeof(*requiredLayers),
	    .result = VK_SUCCESS
	};
	
	pthread_t layerThread;
	bool threadCreated = false;
	bool joined = false;
    
	if (pthread_create(&layerThread, NULL, enableLayers, &layerTask) != 0) {
	    vulkan->result = VK_ERROR_INITIALIZATION_FAILED; 
	    logMessage(LOG_ERROR, "Failed to create layer thread\n");
	    goto clean; 
	}
	threadCreated = true;

	const char **extensions;
	uint32_t extensionCount;
	extensions = glfwGetRequiredInstanceExtensions(&extensionCount);
	if (!extensions) {
	    vulkan->result = VK_ERROR_INITIALIZATION_FAILED;
	    logMessage(LOG_ERROR, "Failed to get instance extensions\n");
	    goto clean;
	}
	
	uint32_t extensionPropertyCount;
	VkExtensionProperties *extensionProperties = NULL;
	vulkan->result = vkEnumerateInstanceExtensionProperties(NULL, &extensionPropertyCount, NULL);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to enumerate instance extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	extensionProperties = malloc(sizeof(*extensionProperties) * extensionPropertyCount);
	if (!extensionProperties) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(LOG_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumerateInstanceExtensionProperties(NULL, &extensionPropertyCount, extensionProperties);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to enumerate instance extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	for (uint32_t i = 0; i < extensionCount; ++i) {
	    bool found = false;
	    for (uint32_t j = 0; j < extensionPropertyCount; ++j) {
		if (strcmp(extensionProperties[j].extensionName, extensions[i]) == 0) {
    		    logMessage(LOG_INFO, "Enabled instance extension: [%s]\n",extensions[i]);
		    found = true;
		    break;
		}
	    }
	    if (!found) {
		vulkan->result = VK_ERROR_EXTENSION_NOT_PRESENT;
		logMessage(LOG_ERROR, "GLFW required extension is not supported: [%s]\n", extensions[i]);
		goto clean;
	    }
	}
	const VkApplicationInfo appInfo = {
	    .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
	    .pNext = NULL,
	    .pApplicationName = "render",
	    .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
	    .pEngineName = "No Engine",
	    .engineVersion = VK_MAKE_VERSION(1, 0, 0),
	    .apiVersion = VK_API_VERSION_1_4
	};
	
	if ((pthread_join(layerThread, NULL)) != 0) {
	    vulkan->result = VK_ERROR_EXTENSION_NOT_PRESENT;
	    logMessage(LOG_ERROR, "Failed to join layer thread\n");
	    goto clean;
	}
	joined = true;
	
	if (layerTask.result != VK_SUCCESS) {
	    vulkan->result = layerTask.result;
	    logMessage(LOG_ERROR, "Failed to enable layer [%d]\n", vulkan->result);
	    goto clean;
	}
	const VkInstanceCreateInfo instanceInfo = {
	    .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
	    .pNext = NULL,
	    .flags = 0,  
	    .pApplicationInfo = &appInfo,
	    .enabledLayerCount = layerTask.layerCount, 
	    .ppEnabledLayerNames = layerTask.layers,
	    .enabledExtensionCount = extensionCount,
	    .ppEnabledExtensionNames = extensions
	};
	vulkan->result = vkCreateInstance(&instanceInfo, NULL, &vulkan->instance);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to create vulkan instance [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
	logMessage(LOG_INFO, "Vulkan instance created\n");
 clean:
	if (threadCreated && !joined) pthread_join(layerThread, NULL);
	free(extensionProperties);
	return vulkan->result;
    }

    void *enableLayers(void *arg)
    {
	LayerTask *layerTask = (LayerTask *)arg;
	VkResult threadResult = layerTask->result;

	const char * const *layers = layerTask->layers;
	uint32_t layerCount = layerTask->layerCount;
	
	uint32_t layerPropertyCount;
	VkLayerProperties *layerProperties = NULL;
	
#if ENABLE_VALIDATION
	threadResult = vkEnumerateInstanceLayerProperties(&layerPropertyCount, NULL);
	if (threadResult != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to enumerate instance layer properties [%d]\n", threadResult);
	    goto clean;
	}
	layerProperties = malloc(sizeof(*layerProperties) * layerPropertyCount);
	if (!layerProperties) {
	    threadResult = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(LOG_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	threadResult = vkEnumerateInstanceLayerProperties(&layerPropertyCount, layerProperties);
	if (threadResult != VK_SUCCESS) {
	    logMessage(LOG_ERROR, "Failed to enumerate instance layer properties [%d]\n", threadResult);
	    goto clean;
	}
	for (size_t i = 0; i < layerCount; ++i) {
	    bool found = false;
	    for (uint32_t j = 0; j < layerPropertyCount; ++j) {
		if (strcmp(layerProperties[j].layerName, layers[i]) == 0) {
		    found = true;
		    logMessage(LOG_INFO, "Enabled layer: [%s]\n", layerProperties[j].layerName);
		    break;
		}
	    }
	    if (!found) {
		threadResult = VK_ERROR_LAYER_NOT_PRESENT;
		logMessage(LOG_ERROR, "Required layer is not supported: [%s]\n", layers[i]);
		goto clean;
	    }
	}
    clean:
	free(layerProperties);
#else
	(void)instance;
	(void)layerPropertyCount;
	(void)layerProperties;
	logMessage(LOG_INFO, "Layer not enabled\n");    
#endif
	layerTask->result = threadResult; 
	return NULL;
    }

#endif

#endif
