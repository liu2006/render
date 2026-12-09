#ifndef L_INSTANCE_H_
#define L_INSTANCE_H_

#if defined(INSTANCE_IMPLEMENTATION)
    int createInstance(Context *context)
    {
	const char *const requiredLayers[] = { "VK_LAYER_KHRONOS_validation" };
	size_t requiredLayerCount = sizeof(requiredLayers) / sizeof(*requiredLayers);
	Vulkan *vulkan = context->vulkan;

#if ENABLE_VALIDATION
	uint32_t layerPropertyCount;
	vulkan->result = vkEnumerateInstanceLayerProperties(&layerPropertyCount, nullptr);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to enumerate layer properties [%d]\n", vulkan->result);
	    goto clean;
	}
	VkLayerProperties *layerProperties = malloc(sizeof(*layerProperties) * layerPropertyCount);
	if (!layerProperties) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumerateInstanceLayerProperties(&layerPropertyCount, layerProperties);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to enumerate layer properties [%d]\n", vulkan->result);
	    goto clean;
	}
	for (size_t i = 0; i < requiredLayerCount; ++i) {
	    bool found = false;
	    for (uint32_t j = 0; j < layerPropertyCount; ++j) {
		if (strcmp(layerProperties[j].layerName, requiredLayers[i]) == 0) {
		    found = true;
		    logMessage(POP_INFO, "Enabled layer: [%s]\n", layerProperties[j].layerName);
		    break;
		}
	    }
	    if (!found) {
		vulkan->result = VK_ERROR_LAYER_NOT_PRESENT;
		logMessage(POP_ERROR, "Required layer is not present: [%s]\n", requiredLayers[i]);
		goto clean;
	    }
	}
#else
	logMessage(POP_INFO, "Layer not enabled\n");    
#endif
	uint32_t glfwExtensionCount;
	const char **glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
	if (!glfwExtensions) {
	    vulkan->result = VK_ERROR_UNKNOWN;
	    logMessage(POP_ERROR, "Failed to get extensions from glfw\n");
	    goto clean;
	}
	
	uint32_t extensionPropertyCount;
	VkExtensionProperties *extensionProperties = nullptr;
	vulkan->result = vkEnumerateInstanceExtensionProperties(nullptr, &extensionPropertyCount, nullptr);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to enumerate extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	extensionProperties = malloc(sizeof(*extensionProperties) * extensionPropertyCount);
	if (!extensionProperties) {
	    vulkan->result = VK_ERROR_OUT_OF_HOST_MEMORY;
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    goto clean;
	}
	vulkan->result = vkEnumerateInstanceExtensionProperties(nullptr, &extensionPropertyCount, extensionProperties);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to enumerate extension properties [%d]\n", vulkan->result);
	    goto clean;
	}
	for (uint32_t i = 0; i < glfwExtensionCount; ++i) {
	    bool found = false;
	    for (uint32_t j = 0; j < extensionPropertyCount; ++j) {
		if (strcmp(extensionProperties[j].extensionName, glfwExtensions[i]) == 0) {
		    found = true;
    		    logMessage(POP_INFO, "Enabled extension: [%s]\n", glfwExtensions[i]);
		    break;
		}
	    }
	    if (!found) {
		vulkan->result = VK_ERROR_EXTENSION_NOT_PRESENT;
		logMessage(POP_ERROR, "Required extension is not present: [%s]\n", glfwExtensions[i]);
		goto clean;
	    }
	}
	const VkApplicationInfo appInfo = {
	    .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
	    .pNext = nullptr,
	    .pApplicationName = "render",
	    .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
	    .pEngineName = "No Engine",
	    .engineVersion = VK_MAKE_VERSION(1, 0, 0),
	    .apiVersion = VK_API_VERSION_1_4
	};
	const VkInstanceCreateInfo instanceInfo = {
	    .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,  
	    .pApplicationInfo = &appInfo,
	    .enabledLayerCount = requiredLayerCount, 
	    .ppEnabledLayerNames = requiredLayers,
	    .enabledExtensionCount = glfwExtensionCount,
	    .ppEnabledExtensionNames = glfwExtensions
	};
	vulkan->result = vkCreateInstance(&instanceInfo, nullptr, &vulkan->instance);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create instance [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
	logMessage(POP_INFO, "Vulkan instance created\n");
 clean:
	free(layerProperties);
	free(extensionProperties);
	return vulkan->result;
    }
#endif

#endif
