#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>

#define _POSIX_C_SOURCE 200809L

constexpr int width = 1920;
constexpr int height = 1080;
constexpr uint32_t framesInFlight = 2;
constexpr uint32_t desiredImageCount = 2; 

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

int main(int argc, char **argv)
{
    /* =================================================================================== */

    if (argc != 2) {
	fprintf(stderr, "Usage: %s <shader-file>\n", argv[0]);
	return 1;
    }
    
    /* =================================================================================== */
    
    assert(glfwInit() == GLFW_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow *window = glfwCreateWindow(width, height, "vulkan", nullptr, nullptr); 
    assert(window);
    glfwSetKeyCallback(window, keyCallback);
    
    /* =================================================================================== */
    
    VkResult result;
    VkInstance instance = VK_NULL_HANDLE;

    uint32_t apiVersion;
    result = vkEnumerateInstanceVersion(&apiVersion);
    assert(result == VK_SUCCESS);

    uint32_t major = VK_API_VERSION_MAJOR(apiVersion);
    uint32_t minor = VK_API_VERSION_MINOR(apiVersion);
    uint32_t patch = VK_API_VERSION_PATCH(apiVersion);
    printf("- Vulkan api version: %d.%d.%d\n", major, minor, patch);
    
    const VkApplicationInfo appInfo = {
	.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
	.pNext = nullptr,
	.pApplicationName = "vulkan",
	.applicationVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
	.pEngineName = "No engine",
	.engineVersion = VK_MAKE_API_VERSION(0, 1, 0, 0),
	.apiVersion = apiVersion
    };

    /* =================================================================================== */
    
    uint32_t glfwExtensionCount;
    const char **glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    printf("- Required vulkan instance extension: [%s]\n", *glfwExtensions);

    /* =================================================================================== */
    
    const char *const validationLayers[] = { "VK_LAYER_KHRONOS_validation" };
    const VkInstanceCreateInfo instanceInfo = {
	.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.pApplicationInfo = &appInfo,
	.enabledLayerCount = 1,
	.ppEnabledLayerNames = validationLayers,
	.enabledExtensionCount = glfwExtensionCount,
	.ppEnabledExtensionNames = glfwExtensions
    };
	
    result = vkCreateInstance(&instanceInfo, nullptr, &instance);
    assert(result == VK_SUCCESS);
    
    /* =================================================================================== */
    
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    uint32_t physicalDeviceCount;
    result = vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr);
    assert(result == VK_SUCCESS);
    
    VkPhysicalDevice *physicalDevices = malloc(sizeof(*physicalDevices) * physicalDeviceCount);
    result = vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, physicalDevices);
    assert(result == VK_SUCCESS);

    VkPhysicalDeviceProperties2 physicalDeviceProperties = {
	.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
	.pNext = nullptr,
	.properties = {}
    };
    for (uint32_t i = 0; i < physicalDeviceCount; ++i) {
	vkGetPhysicalDeviceProperties2(physicalDevices[i], &physicalDeviceProperties);
	printf("- Supported physical device: [%s]\n", physicalDeviceProperties.properties.deviceName);
    }
    for (uint32_t i = 0; i < physicalDeviceCount; ++i) {
	vkGetPhysicalDeviceProperties2(physicalDevices[i], &physicalDeviceProperties); 
	if (physicalDeviceProperties.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
	    physicalDevice = physicalDevices[i];
	    printf("- Selected physical device: %s\n", physicalDeviceProperties.properties.deviceName);
	    break;
	}
    }
    free(physicalDevices);
    const VkSampleCountFlagBits sampleCount[] = {
	VK_SAMPLE_COUNT_64_BIT,
	VK_SAMPLE_COUNT_32_BIT,
	VK_SAMPLE_COUNT_16_BIT,
	VK_SAMPLE_COUNT_8_BIT,
	VK_SAMPLE_COUNT_4_BIT,
	VK_SAMPLE_COUNT_2_BIT,
	VK_SAMPLE_COUNT_1_BIT
    };
    vkGetPhysicalDeviceProperties2(physicalDevice, &physicalDeviceProperties);
    VkSampleCountFlags msaaSamples = VK_SAMPLE_COUNT_1_BIT;    
    VkSampleCountFlags sampleCounts = physicalDeviceProperties.properties.limits.framebufferColorSampleCounts &
	physicalDeviceProperties.properties.limits.framebufferDepthSampleCounts;

    for (size_t i = 0, n = sizeof(sampleCount) / sizeof(*sampleCount); i < n; ++i) {
	if (sampleCounts & sampleCount[i]) {
	    msaaSamples = sampleCount[i];
	    break;
	}
    }
    printf("- MSAA: [x%u]\n", msaaSamples);

    /* =================================================================================== */    

    uint32_t queueFamilyPropertyCount;
    vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyPropertyCount, nullptr);
    VkQueueFamilyProperties2 *queueFamilyProperties = malloc(sizeof(*queueFamilyProperties) * queueFamilyPropertyCount);
    assert(queueFamilyProperties);
    for (uint32_t i = 0; i < queueFamilyPropertyCount; ++i) {
	queueFamilyProperties[i].sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2;
	queueFamilyProperties[i].pNext = nullptr;
	queueFamilyProperties[i].queueFamilyProperties = (VkQueueFamilyProperties){};	
    }
    vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyPropertyCount, queueFamilyProperties);
    uint32_t graphicsQueueIndex = UINT32_MAX;
    for (uint32_t i = 0; i < queueFamilyPropertyCount; ++i) {
	if (queueFamilyProperties[i].queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
	    graphicsQueueIndex = i;
	    break;
	}
    }
    assert(graphicsQueueIndex != UINT32_MAX);
    free(queueFamilyProperties);
    
    /* =================================================================================== */
    
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    
    float graphicsQueuePriorities = 1.0f;
    const VkDeviceQueueCreateInfo queueInfo = {
	.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.queueFamilyIndex = graphicsQueueIndex,
	.queueCount = 1,
	.pQueuePriorities = &graphicsQueuePriorities
    };
    const char *const deviceExtensions[] = { "VK_KHR_swapchain" };
    const VkDeviceCreateInfo deviceInfo = {
	.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.queueCreateInfoCount = 1,
	.pQueueCreateInfos = &queueInfo,
	.enabledLayerCount = 0,
	.ppEnabledLayerNames = nullptr,
	.enabledExtensionCount = sizeof(deviceExtensions) / sizeof(*deviceExtensions),
	.ppEnabledExtensionNames = deviceExtensions,
	.pEnabledFeatures = nullptr
    };
    
    result = vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device);
    assert(result == VK_SUCCESS);
    
    vkGetDeviceQueue(device, graphicsQueueIndex, 0, &graphicsQueue);
    
    /* =================================================================================== */

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapChain = VK_NULL_HANDLE;
    
    result = glfwCreateWindowSurface(instance, window, nullptr, &surface);
    assert(result == VK_SUCCESS);

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);
    assert(result == VK_SUCCESS);
    uint32_t imageCount = desiredImageCount;
    if (imageCount < surfaceCapabilities.minImageCount)
	imageCount = surfaceCapabilities.minImageCount;
    if (imageCount > surfaceCapabilities.maxImageCount && surfaceCapabilities.maxImageCount > 0) 
	imageCount = surfaceCapabilities.maxImageCount;

    VkExtent2D imageExtent;
    if (surfaceCapabilities.currentExtent.width != UINT32_MAX) {
	imageExtent = surfaceCapabilities.currentExtent;
    } else {
	int width, height;
	glfwGetFramebufferSize(window, &width, &height);
	imageExtent.width = (uint32_t)width;
	imageExtent.height = (uint32_t)height;
	if (imageExtent.width > surfaceCapabilities.maxImageExtent.width)
	    imageExtent.width = surfaceCapabilities.maxImageExtent.width;
	if (imageExtent.width < surfaceCapabilities.minImageExtent.width)
	    imageExtent.width = surfaceCapabilities.minImageExtent.width;
	if (imageExtent.height > surfaceCapabilities.maxImageExtent.height)
	    imageExtent.height = surfaceCapabilities.maxImageExtent.height;
	if (imageExtent.height < surfaceCapabilities.minImageExtent.height)
	    imageExtent.height = surfaceCapabilities.minImageExtent.height;
    }

    uint32_t surfaceFormatCount;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, nullptr);
    assert(result == VK_SUCCESS);
    
    VkSurfaceFormatKHR *surfaceFormats = malloc(sizeof(*surfaceFormats) * surfaceFormatCount);
    assert(surfaceFormats);
    
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, surfaceFormats);
    assert(result == VK_SUCCESS);
    
    VkSurfaceFormatKHR surfaceFormat = *surfaceFormats;
    for (uint32_t i = 0; i < surfaceFormatCount; ++i) {
	if (surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
	    surfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
	    surfaceFormat = surfaceFormats[i];
	    break;
	}
    }
    free(surfaceFormats);
    
    const VkSwapchainCreateInfoKHR swapChainInfo = {
	.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
	.pNext = nullptr,
	.flags = 0,
	.surface = surface,
	.minImageCount = imageCount,
	.imageFormat = surfaceFormat.format,
	.imageColorSpace = surfaceFormat.colorSpace,
	.imageExtent = imageExtent,
	.imageArrayLayers = 1,
	.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
	.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
	.queueFamilyIndexCount = 0,
	.pQueueFamilyIndices = nullptr,
	.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
	.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
	.presentMode = VK_PRESENT_MODE_FIFO_KHR,
	.clipped = VK_TRUE,
	.oldSwapchain = VK_NULL_HANDLE
    };
    
    result = vkCreateSwapchainKHR(device, &swapChainInfo, nullptr, &swapChain);
    assert(result == VK_SUCCESS);

    uint32_t actualImageCount;
    result = vkGetSwapchainImagesKHR(device, swapChain, &actualImageCount, nullptr);
    assert(result == VK_SUCCESS);
    
    VkImage *images = malloc(sizeof(*images) * imageCount);
    assert(images);

    result = vkGetSwapchainImagesKHR(device, swapChain, &actualImageCount, images);
    assert(result == VK_SUCCESS);
    
    /* =================================================================================== */
    
    VkImageViewCreateInfo imageViewInfo = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
        .image = VK_NULL_HANDLE,
	.viewType = VK_IMAGE_VIEW_TYPE_2D,
	.format = surfaceFormat.format,
	.components = {
	    .r = VK_COMPONENT_SWIZZLE_R,
	    .g = VK_COMPONENT_SWIZZLE_G,
	    .b = VK_COMPONENT_SWIZZLE_B,
	    .a = VK_COMPONENT_SWIZZLE_A
	},
	.subresourceRange = {
	    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
	    .baseMipLevel = 0,
	    .levelCount = 1,
	    .baseArrayLayer = 0,
	    .layerCount = 1
	}
    };
    
    VkImageView *imageViews = malloc(sizeof(*imageViews) * actualImageCount);
    assert(imageViews);
    for (uint32_t i = 0; i < actualImageCount; ++i) {
	imageViewInfo.image = images[i];
	result = vkCreateImageView(device, &imageViewInfo, nullptr, &imageViews[i]);
	assert(result == VK_SUCCESS);
    }

    /* =================================================================================== */

    VkCommandPool commandPool = VK_NULL_HANDLE;
    const VkCommandPoolCreateInfo commandPoolInfo = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
	.pNext = nullptr,
	.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
	.queueFamilyIndex = graphicsQueueIndex
    };
    result = vkCreateCommandPool(device, &commandPoolInfo, nullptr, &commandPool);
    assert(result == VK_SUCCESS);
    
    VkCommandBuffer *commandBuffers = malloc(sizeof(*commandBuffers) * framesInFlight);
    assert(commandBuffers);
    const VkCommandBufferAllocateInfo commandBufferInfo = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
	.pNext = nullptr,
	.commandPool = commandPool,
	.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
	.commandBufferCount = framesInFlight,
    };
    result = vkAllocateCommandBuffers(device, &commandBufferInfo, commandBuffers);
    assert(result == VK_SUCCESS);

    /* =================================================================================== */

    /* VkResult vkResetCommandBuffer( */
    /* 				  VkCommandBuffer                             commandBuffer, */
    /* 				  VkCommandBufferResetFlags                   flags); */

    

    /* =================================================================================== */
    VkImage colorImage = VK_NULL_HANDLE;
    VkImageView colorImageView = VK_NULL_HANDLE;
    VkDeviceMemory colorImageMemory = VK_NULL_HANDLE;
    
    const VkImageCreateInfo colorImageInfo = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.imageType = VK_IMAGE_TYPE_2D,
	.format = surfaceFormat.format,
	.extent = {
	    .width = imageExtent.width,
	    .height = imageExtent.height,
	    .depth = 1
	},
	.mipLevels = 1,
	.arrayLayers = 1,
	.samples = msaaSamples,
	.tiling = VK_IMAGE_TILING_OPTIMAL,
	.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
	.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	.queueFamilyIndexCount = 0,
	.pQueueFamilyIndices = nullptr,
	.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
    };
    
    result = vkCreateImage(device, &colorImageInfo, nullptr, &colorImage);
    assert(result == VK_SUCCESS);

    const VkImageMemoryRequirementsInfo2 imageRequirementsInfo = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2,
	.pNext = nullptr,
	.image = colorImage
    };

    VkMemoryRequirements2 memoryRequirements = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
	.pNext = nullptr,
	.memoryRequirements = {}
    };

    vkGetImageMemoryRequirements2(device, &imageRequirementsInfo, &memoryRequirements);
    
    VkPhysicalDeviceMemoryProperties2 memoryProperties = {
	.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2,
	.pNext = nullptr,
	.memoryProperties = {}
    };
    
    vkGetPhysicalDeviceMemoryProperties2(physicalDevice, &memoryProperties);
    
    uint32_t memoryIndex = UINT32_MAX;
    for (uint32_t i = 0; i < memoryProperties.memoryProperties.memoryTypeCount; ++i) {
	if (!(memoryRequirements.memoryRequirements.memoryTypeBits & (1 << i)))
	    continue;
	if (memoryProperties.memoryProperties.memoryTypes[i].propertyFlags &
	    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
	    memoryIndex = i;
	    break;
	}
    }
    assert(memoryIndex != UINT32_MAX);
    
    const VkMemoryAllocateInfo allocateInfo = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.pNext = nullptr,
	.allocationSize = memoryRequirements.memoryRequirements.size,
	.memoryTypeIndex = memoryIndex
    };
    
    result = vkAllocateMemory(device, &allocateInfo, nullptr, &colorImageMemory);
    assert(result == VK_SUCCESS);
    
    result = vkBindImageMemory(device, colorImage, colorImageMemory, 0);
    assert(result == VK_SUCCESS);

    imageViewInfo.image = colorImage;
    result = vkCreateImageView(device, &imageViewInfo, nullptr, &colorImageView);
    assert(result == VK_SUCCESS);

    /* =================================================================================== */

    VkPipeline graphicsPipeline = VK_NULL_HANDLE;
    VkShaderModule shaderModule = VK_NULL_HANDLE;

    FILE *shaderFile = fopen(argv[1], "rb");
    assert(shaderFile);
    assert(fseek(shaderFile, 0, SEEK_END) == 0);
    long position = ftell(shaderFile);
    assert(position != -1);
    size_t codeSize = (size_t)position;
    assert(fseek(shaderFile, 0, SEEK_SET) == 0);

    uint32_t *shaderCode = malloc(codeSize);
    assert(shaderCode);

    assert(fread(shaderCode, sizeof(*shaderCode), codeSize / sizeof(*shaderCode), shaderFile)
	== codeSize / sizeof(*shaderCode));
    
    const VkShaderModuleCreateInfo shaderModuleInfo = {
	.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.codeSize = codeSize,
	.pCode = shaderCode
    };
    result = vkCreateShaderModule(device, &shaderModuleInfo, nullptr, &shaderModule);
    assert(result == VK_SUCCESS);
    
    const VkPipelineShaderStageCreateInfo vertexStageInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.stage = VK_SHADER_STAGE_VERTEX_BIT,
	.module = shaderModule,
	.pName = "vertMain",
	.pSpecializationInfo = nullptr
    };
    const VkPipelineShaderStageCreateInfo fragShaderStageInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
	.module = shaderModule,
	.pName = "fragMain",
	.pSpecializationInfo = nullptr
    };
    VkPipelineShaderStageCreateInfo shaderStages[] = { vertexStageInfo, fragShaderStageInfo };

/*     const VkGraphicsPipelineCreateInfo graphicsPipelineInfo = { */
/* 	.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, */
/* 	.pNext = nullptr, */
/* 	.flags = 0, */
/* 	.stageCount = sizeof(shaderStages) / sizeof(*shaderStages), */
/* 	.pStages = shaderStages, */
/* 	const VkPipelineVertexInputStateCreateInfo*      pVertexInputState; */
/* 	const VkPipelineInputAssemblyStateCreateInfo*    pInputAssemblyState; */
/* 	const VkPipelineTessellationStateCreateInfo*     pTessellationState; */
/* 	const VkPipelineViewportStateCreateInfo*         pViewportState; */
/* 	const VkPipelineRasterizationStateCreateInfo*    pRasterizationState; */
/* 	const VkPipelineMultisampleStateCreateInfo*      pMultisampleState; */
/* 	const VkPipelineDepthStencilStateCreateInfo*     pDepthStencilState; */
/* 	const VkPipelineColorBlendStateCreateInfo*       pColorBlendState; */
/* 	const VkPipelineDynamicStateCreateInfo*          pDynamicState; */
/* 	VkPipelineLayout                                 layout; */
/* 	VkRenderPass                                     renderPass; */
/* 	uint32_t                                         subpass; */
/* 	VkPipeline                                       basePipelineHandle; */
/* 	int32_t                                          basePipelineIndex; */
/*     }; */
/*     result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &graphicsPipelineInfo, nullptr, graphicsPipeline); */
/* assert(result == VK_SUCCESS); */
    
    /* =================================================================================== */
    while (!glfwWindowShouldClose(window)) {
	glfwPollEvents();
    }

    //===================================================================================

    vkDestroyShaderModule(device, shaderModule, nullptr);
    
    vkDestroyImageView(device, colorImageView, nullptr);
    vkDestroyImage(device, colorImage, nullptr);
    vkFreeMemory(device, colorImageMemory, nullptr);

    vkFreeCommandBuffers(device, commandPool, framesInFlight, commandBuffers);
    vkDestroyCommandPool(device, commandPool, nullptr);
    
    for (uint32_t i = 0; i < actualImageCount; ++i) {
	vkDestroyImageView(device, imageViews[i], nullptr);
    }
    free(imageViews);
    vkDestroySwapchainKHR(device, swapChain, nullptr);
    
    vkDestroyDevice(device, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)scancode;
    if (((key == GLFW_KEY_C && (mods == GLFW_MOD_CONTROL)) || key == GLFW_KEY_ESCAPE) && action == GLFW_PRESS) {
	glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}
