#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <vulkan/vulkan.h>
#include <time.h>
#include <GLFW/glfw3.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>

constexpr int WIDTH = 1920;
constexpr int HEIGHT = 1080;
constexpr uint32_t FRAMES_IN_FLIGHT = 2;
constexpr uint32_t IMAGE_COUNT = 2;

typedef struct Vertex {
    float position[3];
    float color[3];
} Vertex;

typedef struct Context {
    bool framebufferResized;
} Context;

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);

void recreateSwapChain(VkPhysicalDevice physicalDevice,
		       VkDevice device,
		       VkSurfaceKHR *surface,
		       GLFWwindow *window,
		       VkSwapchainKHR *swapChain,
		       VkExtent2D *imageExtent,
		       uint32_t *imageCount,
		       VkSurfaceFormatKHR *surfaceFormat,
		       VkSampleCountFlags msaaSamples,
		       VkImage *colorImage,
		       VkImageView *colorImageView,
		       VkDeviceMemory *colorImageMemory,
		       VkImage **images,
		       VkImageView **imageViews);

void createColorResources(VkPhysicalDevice physicalDevice,
			  VkDevice device,
			  VkExtent2D imageExtent,
			  VkSurfaceFormatKHR surfaceFormat,
			  VkSampleCountFlags msaaSamples,
			  VkImage *colorImage,
			  VkImageView *colorImageView,
			  VkDeviceMemory *colorImageMemory);

void createSwapChain(VkPhysicalDevice physicalDevice,
		     VkDevice device,
		     VkSurfaceKHR *surface,
		     GLFWwindow *window,
		     VkSwapchainKHR *swapChain,
		     VkExtent2D *imageExtent,
		     uint32_t *imageCount,
		     VkSurfaceFormatKHR *surfaceFormat,
		     VkImage **images,
		     VkImageView **imageViews);

void createBuffer(VkDevice device,
		  VkPhysicalDevice physicalDevice,
		  VkBuffer *buffer,
		  VkDeviceMemory *bufferMemory,
		  VkDeviceSize size,
		  VkBufferUsageFlags usage,
		  VkMemoryPropertyFlags properties);

void framebufferSizeCallback(GLFWwindow* window, int width, int height);

int main(int argc, char **argv)
{
    /* =================================================================================== */

    (void)argc;
    (void)argv;
    /* if (argc != 2) { */
    /* 	fprintf(stderr, "Usage: %s <shader-file>\n", argv[0]); */
    /* 	return 1; */
    /* } */

    /* =================================================================================== */

    struct timespec startTime, currentTime;
    clock_gettime(CLOCK_MONOTONIC, &startTime);

    /* =================================================================================== */

    Context context = {};
    assert(glfwInit() == GLFW_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow *window = glfwCreateWindow(WIDTH, HEIGHT, "vulkan", nullptr, nullptr); 
    assert(window);
    glfwSetKeyCallback(window, keyCallback);
    
    glfwSetWindowUserPointer(window, &context);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        
    /* =================================================================================== */
    
    VkResult result = VK_SUCCESS;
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
    VkInstanceCreateInfo instanceInfo = {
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
    VkSampleCountFlagBits sampleCount[] = {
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
	queueFamilyProperties[i] = (VkQueueFamilyProperties2) {
	    .sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2,
	    .pNext = nullptr,
	    .queueFamilyProperties = {}
	}; 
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
    VkDeviceQueueCreateInfo queueInfo = {
	.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.queueFamilyIndex = graphicsQueueIndex,
	.queueCount = 1,
	.pQueuePriorities = &graphicsQueuePriorities
    };
    
    const char *const deviceExtensions[] = { "VK_KHR_swapchain" };

    VkPhysicalDeviceVulkan13Features vulkan13Features = {
	.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
	.pNext = nullptr,
	.dynamicRendering = VK_TRUE,
	.synchronization2 = VK_TRUE
    };

    VkPhysicalDeviceFeatures2 deviceFeatures = {
	.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
	.pNext = &vulkan13Features,
	.features = {
	    .sampleRateShading = VK_TRUE
	}
    };
    VkDeviceCreateInfo deviceInfo = {
	.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
	.pNext = &deviceFeatures,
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
    VkExtent2D imageExtent;
    uint32_t imageCount = IMAGE_COUNT;
    VkSurfaceFormatKHR surfaceFormat;
    VkImage *images = nullptr;
    VkImageView *imageViews = nullptr;

    result = glfwCreateWindowSurface(instance, window, nullptr, &surface);
    assert(result == VK_SUCCESS);

    createSwapChain(physicalDevice,
		    device,
		    &surface,
		    window,
		    &swapChain,
		    &imageExtent,
		    &imageCount,
		    &surfaceFormat,
		    &images,
		    &imageViews);

    /* =================================================================================== */

    VkBufferUsageFlags usage;
    VkMemoryPropertyFlags properties;

    /* =================================================================================== */
    
    VkImage colorImage = VK_NULL_HANDLE;
    VkImageView colorImageView = VK_NULL_HANDLE;
    VkDeviceMemory colorImageMemory = VK_NULL_HANDLE;
    
    createColorResources(physicalDevice,
			 device,
			 imageExtent,
			 surfaceFormat,
			 msaaSamples,
			 &colorImage,
			 &colorImageView,
			 &colorImageMemory);

    /* =================================================================================== */

    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkCommandPoolCreateInfo commandPoolInfo = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
	.pNext = nullptr,
	.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
	.queueFamilyIndex = graphicsQueueIndex
    };
    result = vkCreateCommandPool(device, &commandPoolInfo, nullptr, &commandPool);
    assert(result == VK_SUCCESS);
    
    VkCommandBuffer *commandBuffers = malloc(sizeof(*commandBuffers) * FRAMES_IN_FLIGHT);
    assert(commandBuffers);
    VkCommandBufferAllocateInfo commandBufferInfo = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
	.pNext = nullptr,
	.commandPool = commandPool,
	.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
	.commandBufferCount = FRAMES_IN_FLIGHT,
    };
    result = vkAllocateCommandBuffers(device, &commandBufferInfo, commandBuffers);
    assert(result == VK_SUCCESS);
    
    /* =================================================================================== */
    
    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;
    
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;

    Vertex vertices[] = {
	{ .position = { -0.5f, 0.5f, 0.0f }, .color = { 1.0f, 0.0f, 0.0f } },
	{ .position = { 0.0f, -0.5f, 0.0f }, .color = { 0.0f, 1.0f, 0.0f } },
	{ .position = { 0.5f, 0.5f, 0.0f }, .color = { 0.0f, 0.0f, 1.0f } },
    };

    usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    createBuffer(device, physicalDevice, &stagingBuffer, &stagingBufferMemory, sizeof(vertices), usage, properties);
    
    VkMemoryMapInfo stagingMemoryMapInfo = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_MAP_INFO,
	.pNext = nullptr,
	.flags = 0,
	.memory = stagingBufferMemory,
	.offset = 0,
	.size = sizeof(vertices)
    };
    
    void *data = nullptr;
    result = vkMapMemory2(device, &stagingMemoryMapInfo, &data);
    assert(result == VK_SUCCESS);

    memcpy(data, vertices, sizeof(vertices));
    
    VkMemoryUnmapInfo stagingMemoryUnmapInfo = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO,
	.pNext = nullptr,
	.flags = 0,
	.memory = stagingBufferMemory,
    };
    result = vkUnmapMemory2(device, &stagingMemoryUnmapInfo);
    assert(result == VK_SUCCESS);

    /* =================================================================================== */
    
    VkCommandBuffer commandCopyBuffer = VK_NULL_HANDLE;

    usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    createBuffer(device, physicalDevice, &vertexBuffer, &vertexBufferMemory, sizeof(vertices), usage, properties);

    VkCommandBufferAllocateInfo commandCopyBufferInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
	.pNext = nullptr,
	.commandPool = commandPool,
	.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
	.commandBufferCount = 1
    };
    
    result = vkAllocateCommandBuffers(device, &commandCopyBufferInfo, &commandCopyBuffer);
    assert(result == VK_SUCCESS);
    
    VkCommandBufferBeginInfo commandBeginInfo = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
	.pNext = nullptr,
	.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	.pInheritanceInfo = nullptr,
    };

    result = vkBeginCommandBuffer(commandCopyBuffer, &commandBeginInfo);
    assert(result == VK_SUCCESS);

    VkBufferCopy2 bufferCopy = {
	.sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
	.pNext = nullptr,
	.srcOffset = 0,
	.dstOffset = 0,
	.size = sizeof(vertices)
    };
    VkCopyBufferInfo2 copyBufferInfo = {
	.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
	.pNext = nullptr,
	.srcBuffer = stagingBuffer,
	.dstBuffer = vertexBuffer,
	.regionCount = 1,
	.pRegions = &bufferCopy
    };
    vkCmdCopyBuffer2(commandCopyBuffer, &copyBufferInfo);
    result = vkEndCommandBuffer(commandCopyBuffer);
    assert(result == VK_SUCCESS);

    VkCommandBufferSubmitInfo commandBufferSubmitInfo = {
	.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
	.pNext = nullptr,
	.commandBuffer = commandCopyBuffer,
	.deviceMask = 0b00000001
    };

    VkSubmitInfo2 submitInfo = {
	.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
	.pNext = nullptr,
	.flags = 0,
	.waitSemaphoreInfoCount = 0,
	.pWaitSemaphoreInfos = nullptr,
	.commandBufferInfoCount = 1,
	.pCommandBufferInfos = &commandBufferSubmitInfo,
	.signalSemaphoreInfoCount = 0,
	.pSignalSemaphoreInfos = nullptr
    };
    
    VkFence copyBufferFence = VK_NULL_HANDLE;
    VkFenceCreateInfo fenceInfo = {
	.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0
    };
    result = vkCreateFence(device, &fenceInfo, nullptr, &copyBufferFence);
    assert(result == VK_SUCCESS);

    result = vkQueueSubmit2(graphicsQueue, 1, &submitInfo, copyBufferFence);
    assert(result == VK_SUCCESS);

    result = vkWaitForFences(device, 1, &copyBufferFence, VK_TRUE, UINT64_MAX);
    assert(result == VK_SUCCESS);

    vkDestroyFence(device, copyBufferFence, nullptr);
    vkDestroyBuffer(device, stagingBuffer, nullptr);
    vkFreeMemory(device, stagingBufferMemory, nullptr);

    /* =================================================================================== */

    VkPipeline graphicsPipeline = VK_NULL_HANDLE;
    VkShaderModule shaderModule = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

    char shaderPath[256];
    const char *home = getenv("HOME"); 
    snprintf(shaderPath, sizeof(shaderPath), "%s/Programming/projects/render/demo/shaders/slang.spv", home);
    printf("- Shader path: %s\n", shaderPath);
    
    FILE *shaderFile = fopen(shaderPath, "rb");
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
    
    VkShaderModuleCreateInfo shaderModuleInfo = {
	.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.codeSize = codeSize,
	.pCode = shaderCode
    };
    result = vkCreateShaderModule(device, &shaderModuleInfo, nullptr, &shaderModule);
    assert(result == VK_SUCCESS);
    free(shaderCode);
    
    VkPipelineShaderStageCreateInfo vertexStageInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.stage = VK_SHADER_STAGE_VERTEX_BIT,
	.module = shaderModule,
	.pName = "vertMain",
	.pSpecializationInfo = nullptr
    };
    VkPipelineShaderStageCreateInfo fragShaderStageInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
	.module = shaderModule,
	.pName = "fragMain",
	.pSpecializationInfo = nullptr
    };
    VkPipelineShaderStageCreateInfo shaderStages[] = { vertexStageInfo, fragShaderStageInfo };

    VkVertexInputBindingDescription vertexBinding = {
	.binding = 0,
	.stride = sizeof(Vertex),
	.inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };
    VkVertexInputAttributeDescription vertexAttribute[] = {
	{
	    .location = 0,
	    .binding = 0,
	    .format = VK_FORMAT_R32G32B32_SFLOAT,
	    .offset = offsetof(Vertex, position),
	},
	{
	    .location = 1,
	    .binding = 0,
	    .format = VK_FORMAT_R32G32B32_SFLOAT,
	    .offset = offsetof(Vertex, color),
	}
    };
    VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.vertexBindingDescriptionCount = 1,
	.pVertexBindingDescriptions = &vertexBinding,
	.vertexAttributeDescriptionCount = 2,
	.pVertexAttributeDescriptions = vertexAttribute
    };
    VkPipelineInputAssemblyStateCreateInfo assemblyInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
	.primitiveRestartEnable = VK_FALSE
    };
    VkPipelineViewportStateCreateInfo viewportInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.viewportCount = 1,
	.pViewports = nullptr,
	.scissorCount = 1,
	.pScissors = nullptr
    };
    VkPipelineRasterizationStateCreateInfo rasterizationInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.depthClampEnable = VK_FALSE,
	.rasterizerDiscardEnable = VK_FALSE,
	.polygonMode = VK_POLYGON_MODE_FILL,
	.cullMode = VK_CULL_MODE_BACK_BIT,
	.frontFace = VK_FRONT_FACE_CLOCKWISE,
	.depthBiasEnable = VK_FALSE,
	.depthBiasConstantFactor = 0.0f,
	.depthBiasClamp = 0.0f,
	.depthBiasSlopeFactor = 0.0f,
	.lineWidth = 1.0f
    };
    VkSampleMask sampleMask = 0xFFFFFFFF;
    VkPipelineMultisampleStateCreateInfo multiSampleInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.rasterizationSamples = msaaSamples,
	.sampleShadingEnable = VK_TRUE,
	.minSampleShading = 1.0f,
	.pSampleMask = &sampleMask,
	.alphaToCoverageEnable = VK_FALSE,
	.alphaToOneEnable = VK_FALSE,
    };
    VkPipelineColorBlendAttachmentState colorBlendAttachment = {
	.blendEnable = VK_TRUE,
	.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR,
	.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
	.colorBlendOp = VK_BLEND_OP_ADD,
	.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
	.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
	.alphaBlendOp = VK_BLEND_OP_ADD,
	.colorWriteMask = (VkColorComponentFlags){
	    VK_COLOR_COMPONENT_R_BIT |
		VK_COLOR_COMPONENT_G_BIT |
		VK_COLOR_COMPONENT_B_BIT |
		VK_COLOR_COMPONENT_A_BIT
	}
    };
    VkPipelineColorBlendStateCreateInfo colorBlendInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.logicOpEnable = VK_FALSE,
	.logicOp = VK_LOGIC_OP_COPY,
	.attachmentCount = 1,
	.pAttachments = &colorBlendAttachment,
	.blendConstants = { 0.5f, 0.5f, 0.5f, 1.0f }
    };
    VkDynamicState dynamicStates[] = {
    	VK_DYNAMIC_STATE_VIEWPORT,
	VK_DYNAMIC_STATE_SCISSOR,
	VK_DYNAMIC_STATE_VERTEX_INPUT_BINDING_STRIDE
    };
    VkPipelineDynamicStateCreateInfo dynamicInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.dynamicStateCount = sizeof(dynamicStates) / sizeof(*dynamicStates),
	.pDynamicStates = dynamicStates
    };
    VkPipelineLayoutCreateInfo layoutInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.setLayoutCount = 0,
	.pSetLayouts = nullptr,
	.pushConstantRangeCount = 0,
	.pPushConstantRanges = nullptr
    };
    result = vkCreatePipelineLayout(device, &layoutInfo, nullptr, &pipelineLayout);
    assert(result == VK_SUCCESS);
    VkPipelineRenderingCreateInfo renderingInfo = {
	.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
	.pNext = nullptr,
	.viewMask = 0,
	.colorAttachmentCount = 1,
	.pColorAttachmentFormats = &surfaceFormat.format,
	.depthAttachmentFormat = VK_FORMAT_UNDEFINED,
	.stencilAttachmentFormat = VK_FORMAT_UNDEFINED
    };
    VkGraphicsPipelineCreateInfo graphicsPipelineInfo = {
	.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
	.pNext = &renderingInfo,
	.flags = 0,
	.stageCount = sizeof(shaderStages) / sizeof(*shaderStages),
	.pStages = shaderStages,
	.pVertexInputState = &vertexInputInfo,
	.pInputAssemblyState = &assemblyInfo,
	.pTessellationState = nullptr,
	.pViewportState = &viewportInfo,
	.pRasterizationState = &rasterizationInfo,
	.pMultisampleState = &multiSampleInfo,
	.pDepthStencilState = nullptr,
	.pColorBlendState = &colorBlendInfo,
	.pDynamicState = &dynamicInfo,
	.layout = pipelineLayout,
	.renderPass = VK_NULL_HANDLE,
	.subpass = 0,
	.basePipelineHandle = VK_NULL_HANDLE,
	.basePipelineIndex = -1
    };
    result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &graphicsPipelineInfo, nullptr, &graphicsPipeline);
    assert(result == VK_SUCCESS);
    
    /* =================================================================================== */

    clock_gettime(CLOCK_MONOTONIC, &currentTime);
    float elapsed = (currentTime.tv_sec - startTime.tv_sec) + (currentTime.tv_nsec - startTime.tv_nsec) * 1e-9;
    printf("- Vulkan initialization: %.3f seconds\n", elapsed);

    /* =================================================================================== */

    fenceInfo = (VkFenceCreateInfo){
	.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
	.pNext = nullptr,
	.flags = VK_FENCE_CREATE_SIGNALED_BIT
    };
    
    VkFence fences[FRAMES_IN_FLIGHT];
    VkSemaphore presentSemaphores[FRAMES_IN_FLIGHT];
    VkSemaphore renderSemaphores[imageCount];

    VkSemaphoreCreateInfo semaphoreInfo = {
	.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0
    };

    for (uint32_t i = 0; i < imageCount; ++i) {
	result = vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderSemaphores[i]);
	assert(result == VK_SUCCESS);
    }
    
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) {
	result = vkCreateFence(device, &fenceInfo, nullptr, &fences[i]);
	assert(result == VK_SUCCESS);
	
	result = vkCreateSemaphore(device, &semaphoreInfo, nullptr, &presentSemaphores[i]);
	assert(result == VK_SUCCESS);
    }
    
    /* =================================================================================== */

    uint32_t frameIndex = 0;
    uint32_t imageIndex = 0;
    
    while (!glfwWindowShouldClose(window)) {
	glfwPollEvents();

	/* =========================================== */
	
	result = vkWaitForFences(device, 1, &fences[frameIndex], VK_TRUE, UINT64_MAX);
	assert(result == VK_SUCCESS);
	
	/* =========================================== */

	VkAcquireNextImageInfoKHR acquireImageInfo = {
	    .sType = VK_STRUCTURE_TYPE_ACQUIRE_NEXT_IMAGE_INFO_KHR,
	    .pNext = nullptr,
	    .swapchain = swapChain,
	    .timeout = UINT64_MAX,
	    .semaphore = presentSemaphores[frameIndex],
	    .fence = VK_NULL_HANDLE,
	    .deviceMask = 0b00000001
	};
	result = vkAcquireNextImage2KHR(device, &acquireImageInfo, &imageIndex);
	
	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
	    recreateSwapChain(physicalDevice,
		       device,
		       &surface,
		       window,
		       &swapChain,
		       &imageExtent,
		       &imageCount,
		       &surfaceFormat,
		       msaaSamples,
		       &colorImage,
		       &colorImageView,
		       &colorImageMemory,
		       &images,
		       &imageViews);

	    continue;
	}
	assert(result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR);
	
	/* =========================================== */
	
	result = vkResetFences(device, 1, &fences[frameIndex]);
	assert(result == VK_SUCCESS);

	/* =========================================== */
	result = vkResetCommandBuffer(commandBuffers[frameIndex], VK_COMMAND_BUFFER_RESET_RELEASE_RESOURCES_BIT);
	assert(result == VK_SUCCESS);

	/* =========================================== */

	commandBeginInfo = (VkCommandBufferBeginInfo){
	    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .pInheritanceInfo = nullptr
	};
	
	result = vkBeginCommandBuffer(commandBuffers[frameIndex], &commandBeginInfo);
	assert(result == VK_SUCCESS);

	VkImageMemoryBarrier2 beginBarriers[] = {
	    {
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.pNext = nullptr,
		.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.srcAccessMask = VK_ACCESS_NONE,
		.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
		.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = colorImage,
		.subresourceRange = (VkImageSubresourceRange){
		    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		    .baseMipLevel = 0,
		    .levelCount = 1,
		    .baseArrayLayer = 0,
		    .layerCount = 1
		}
	    },
	    {
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.pNext = nullptr,
		.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.srcAccessMask = VK_ACCESS_NONE,
		.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
		.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = images[imageIndex],
		.subresourceRange = (VkImageSubresourceRange){
		    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		    .baseMipLevel = 0,
		    .levelCount = 1,
		    .baseArrayLayer = 0,
		    .layerCount = 1
		}
	    }
	};
	VkDependencyInfo dependencyInfo = {
	    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
	    .pNext = nullptr,
	    .dependencyFlags = 0,
	    .memoryBarrierCount = 0,
	    .pMemoryBarriers = nullptr,
	    .bufferMemoryBarrierCount = 0,
	    .pBufferMemoryBarriers = nullptr, 
	    .imageMemoryBarrierCount = 2,
	    .pImageMemoryBarriers = beginBarriers
	};
	
	vkCmdPipelineBarrier2(commandBuffers[frameIndex], &dependencyInfo);

	VkRenderingAttachmentInfo renderingAttachmentInfo = {
	    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
	    .pNext = nullptr,
	    .imageView = colorImageView,
	    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
	    .resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT,
	    .resolveImageView = imageViews[imageIndex],
            .resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
	    .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
	    .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
	    .clearValue = {
		.color = {
		    .float32 = { 0.0f, 0.0f, 0.0f, 1.0f }
		},
	    }
	};
	VkRenderingInfo renderingInfo = {
	    .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .renderArea = {
		.offset = {
		    .x = 0,
		    .y = 0
		},
		.extent = {
		    .width = imageExtent.width,
		    .height = imageExtent.height
		}
	    },
	    .layerCount = 1,
	    .viewMask = 0,
	    .colorAttachmentCount = 1,
	    .pColorAttachments = &renderingAttachmentInfo,
	    .pDepthAttachment = nullptr,
	    .pStencilAttachment = nullptr,
	};
	
	vkCmdBeginRendering(commandBuffers[frameIndex], &renderingInfo);

	vkCmdBindPipeline(commandBuffers[frameIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);

	VkDeviceSize offset = 0;
	VkDeviceSize size = sizeof(vertices);
	VkDeviceSize stride = sizeof(Vertex);
	vkCmdBindVertexBuffers2(commandBuffers[frameIndex], 0, 1, &vertexBuffer, &offset, &size, &stride);

	VkViewport viewport = {
	    .x = 0,
	    .y = 0,
	    .width = imageExtent.width,
	    .height = imageExtent.height,
	    .minDepth = 0.0f,
	    .maxDepth = 1.0f
	};
	
	vkCmdSetViewport(commandBuffers[frameIndex], 0, 1, &viewport);

	VkRect2D scissor = {
	    .offset = {
		.x = 0,
		.y = 0
	    },
	    .extent = {
		.width = imageExtent.width,
		.height = imageExtent.height
	    }
	};
	vkCmdSetScissor(commandBuffers[frameIndex], 0, 1, &scissor);

	vkCmdDraw(commandBuffers[frameIndex], 3, 1, 0, 0);
	
	vkCmdEndRendering(commandBuffers[frameIndex]);

	VkImageMemoryBarrier2 endBarrier = {
	    .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
	    .pNext = nullptr,
	    .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
	    .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
	    .dstStageMask = VK_PIPELINE_STAGE_NONE,
	    .dstAccessMask = VK_ACCESS_NONE,
	    .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
	    .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
	    .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
	    .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
	    .image = images[imageIndex],
	    .subresourceRange = (VkImageSubresourceRange){
		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.baseMipLevel = 0,
		.levelCount = 1,
		.baseArrayLayer = 0,
		.layerCount = 1
	    }
	};
	dependencyInfo = (VkDependencyInfo){
	    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
	    .pNext = nullptr,
	    .dependencyFlags = 0,
	    .memoryBarrierCount = 0,
	    .pMemoryBarriers = nullptr,
	    .bufferMemoryBarrierCount = 0,
	    .pBufferMemoryBarriers = nullptr,
	    .imageMemoryBarrierCount = 1,
	    .pImageMemoryBarriers = &endBarrier
	};
	vkCmdPipelineBarrier2(commandBuffers[frameIndex], &dependencyInfo);

	result = vkEndCommandBuffer(commandBuffers[frameIndex]);
	assert(result == VK_SUCCESS);

	VkSemaphoreSubmitInfo waitSemaphoreInfo = {
	    .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
	    .pNext = nullptr,
	    .semaphore = presentSemaphores[frameIndex],
	    .value = 0,
	    .stageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
	    .deviceIndex = 0
	};
	VkCommandBufferSubmitInfo commandBufferSubmitInfo = {
	    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
	    .pNext = nullptr,
	    .commandBuffer = commandBuffers[frameIndex],
	    .deviceMask = 0b00000001
	};
	VkSemaphoreSubmitInfo signalSemaphoreInfo = {
	    .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
	    .pNext = nullptr,
	    .semaphore = renderSemaphores[imageIndex],
	    .value = 0,
	    .stageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
	    .deviceIndex = 0
	};
	submitInfo = (VkSubmitInfo2){
	    .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
	    .pNext = nullptr,
	    .flags = 0,
	    .waitSemaphoreInfoCount = 1,
	    .pWaitSemaphoreInfos = &waitSemaphoreInfo,
	    .commandBufferInfoCount = 1,
	    .pCommandBufferInfos = &commandBufferSubmitInfo,
	    .signalSemaphoreInfoCount = 1,
	    .pSignalSemaphoreInfos = &signalSemaphoreInfo
	};
	result = vkQueueSubmit2(graphicsQueue, 1, &submitInfo, fences[frameIndex]);
	assert(result == VK_SUCCESS);

	VkPresentInfoKHR presentInfo = {
	    .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
	    .pNext = nullptr,
	    .waitSemaphoreCount = 1,
	    .pWaitSemaphores = &renderSemaphores[imageIndex],
	    .swapchainCount = 1,
	    .pSwapchains = &swapChain,
	    .pImageIndices = &imageIndex,
	    .pResults = nullptr
	};
	result = vkQueuePresentKHR(graphicsQueue, &presentInfo);
	
	if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR || context.framebufferResized) {
	    recreateSwapChain(physicalDevice,
		       device,
		       &surface,
		       window,
		       &swapChain,
		       &imageExtent,
		       &imageCount,
		       &surfaceFormat,
		       msaaSamples,
		       &colorImage,
		       &colorImageView,
		       &colorImageMemory,
		       &images,
		       &imageViews);
	    context.framebufferResized = false;
	    continue;
	}
	assert(result == VK_SUCCESS);
	
	/* =========================================== */
	
	frameIndex = (frameIndex + 1) % FRAMES_IN_FLIGHT;
    }

    /* =================================================================================== */

    result = vkDeviceWaitIdle(device);
    assert(result == VK_SUCCESS);
    
    /* =================================================================================== */

    for (uint32_t i = 0; i < imageCount; ++i) {
	vkDestroySemaphore(device, renderSemaphores[i], nullptr);
    }
    for (uint32_t i = 0; i < FRAMES_IN_FLIGHT; ++i) {
	vkDestroySemaphore(device, presentSemaphores[i], nullptr);
	vkDestroyFence(device, fences[i], nullptr);
    }

    vkDestroyPipeline(device, graphicsPipeline, nullptr);
    vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
    vkDestroyShaderModule(device, shaderModule, nullptr);

    vkDestroyBuffer(device, vertexBuffer, nullptr);
    vkFreeMemory(device, vertexBufferMemory, nullptr);

    vkFreeCommandBuffers(device, commandPool, FRAMES_IN_FLIGHT, commandBuffers);
    free(commandBuffers);
    vkDestroyCommandPool(device, commandPool, nullptr);
    
    vkDestroyImageView(device, colorImageView, nullptr);
    vkDestroyImage(device, colorImage, nullptr);
    vkFreeMemory(device, colorImageMemory, nullptr);
    
    for (uint32_t i = 0; i < imageCount; ++i) {
	vkDestroyImageView(device, imageViews[i], nullptr);
    }
    free(imageViews);
    
    free(images);
    vkDestroySwapchainKHR(device, swapChain, nullptr);
    
    vkDestroyDevice(device, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

void createSwapChain(VkPhysicalDevice physicalDevice,
		     VkDevice device,
		     VkSurfaceKHR *surface,
		     GLFWwindow *window,
		     VkSwapchainKHR *swapChain,
		     VkExtent2D *imageExtent,
		     uint32_t *imageCount,
		     VkSurfaceFormatKHR *surfaceFormat,
		     VkImage **images,
		     VkImageView **imageViews)
{
    VkResult result;

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, *surface, &surfaceCapabilities);
    assert(result == VK_SUCCESS);
    if (*imageCount < surfaceCapabilities.minImageCount)
	*imageCount = surfaceCapabilities.minImageCount;
    if (*imageCount > surfaceCapabilities.maxImageCount && surfaceCapabilities.maxImageCount > 0) 
	*imageCount = surfaceCapabilities.maxImageCount;


    if (surfaceCapabilities.currentExtent.width != UINT32_MAX) {
	*imageExtent = surfaceCapabilities.currentExtent;
    } else {
	int width, height;
	glfwGetFramebufferSize(window, &width, &height);
	imageExtent->width = (uint32_t)width;
	imageExtent->height = (uint32_t)height;
	if (imageExtent->width > surfaceCapabilities.maxImageExtent.width)
	    imageExtent->width = surfaceCapabilities.maxImageExtent.width;
	if (imageExtent->width < surfaceCapabilities.minImageExtent.width)
	    imageExtent->width = surfaceCapabilities.minImageExtent.width;
	if (imageExtent->height > surfaceCapabilities.maxImageExtent.height)
	    imageExtent->height = surfaceCapabilities.maxImageExtent.height;
	if (imageExtent->height < surfaceCapabilities.minImageExtent.height)
	    imageExtent->height = surfaceCapabilities.minImageExtent.height;
    }
    
    uint32_t surfaceFormatCount;
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, *surface, &surfaceFormatCount, nullptr);
    assert(result == VK_SUCCESS);
    
    VkSurfaceFormatKHR *surfaceFormats = malloc(sizeof(*surfaceFormats) * surfaceFormatCount);
    assert(surfaceFormats);
    
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, *surface, &surfaceFormatCount, surfaceFormats);
    assert(result == VK_SUCCESS);
    
    *surfaceFormat = *surfaceFormats;
    for (uint32_t i = 0; i < surfaceFormatCount; ++i) {
	if (surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
	    surfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
	    *surfaceFormat = surfaceFormats[i];
	    break;
	}
    }
    free(surfaceFormats);
    
    VkSwapchainCreateInfoKHR swapChainInfo = {
	.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
	.pNext = nullptr,
	.flags = 0,
	.surface = *surface,
	.minImageCount = *imageCount,
	.imageFormat = surfaceFormat->format,
	.imageColorSpace = surfaceFormat->colorSpace,
	.imageExtent = *imageExtent,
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
    
    result = vkCreateSwapchainKHR(device, &swapChainInfo, nullptr, swapChain);
    assert(result == VK_SUCCESS);
    
    *images = malloc(sizeof(**images) * *imageCount);
    assert(*images);

    result = vkGetSwapchainImagesKHR(device, *swapChain, imageCount, *images);
    assert(result == VK_SUCCESS);
    
    VkImageViewCreateInfo imageViewInfo = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
        .image = VK_NULL_HANDLE,
	.viewType = VK_IMAGE_VIEW_TYPE_2D,
	.format = surfaceFormat->format,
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
    
    *imageViews = malloc(sizeof(**imageViews) * *imageCount);
    assert(*imageViews);
    for (uint32_t i = 0; i < *imageCount; ++i) {
	imageViewInfo.image = (*images)[i];
	result = vkCreateImageView(device, &imageViewInfo, nullptr, &(*imageViews)[i]);
	assert(result == VK_SUCCESS);
    }
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    if (((key == GLFW_KEY_C && (mods == GLFW_MOD_CONTROL)) || key == GLFW_KEY_ESCAPE) && action == GLFW_PRESS) {
	glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

void createBuffer(VkDevice device,
		  VkPhysicalDevice physicalDevice,
		  VkBuffer *buffer,
		  VkDeviceMemory *bufferMemory,
		  VkDeviceSize size,
		  VkBufferUsageFlags usage,
		  VkMemoryPropertyFlags properties)
{
    VkResult result = VK_SUCCESS;
    VkBufferCreateInfo bufferInfo = {
	.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
	.pNext = nullptr,
	.flags = 0,
	.size = size,
	.usage = usage,
	.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	.queueFamilyIndexCount = 0,
	.pQueueFamilyIndices = nullptr
    };

    result = vkCreateBuffer(device, &bufferInfo, nullptr, buffer);
    assert(result == VK_SUCCESS);
    
    VkBufferMemoryRequirementsInfo2 bufferMemoryRequirementsInfo = {
	.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2,
	.pNext = nullptr,
	.buffer = *buffer
    };

    VkMemoryRequirements2 memoryRequirements = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
	.pNext = nullptr,
	.memoryRequirements = {}
    };
    vkGetBufferMemoryRequirements2(device, &bufferMemoryRequirementsInfo, &memoryRequirements);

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
	if ((memoryProperties.memoryProperties.memoryTypes[i].propertyFlags & (properties)) != properties)
	    continue;
	memoryIndex = i;
    }
    assert(memoryIndex != UINT32_MAX);
    
    VkMemoryAllocateInfo memoryAllocateInfo = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.pNext = nullptr,
	.allocationSize = memoryRequirements.memoryRequirements.size,
	.memoryTypeIndex = memoryIndex
    };
    
    result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, bufferMemory);
    assert(result == VK_SUCCESS);
    
    VkBindBufferMemoryInfo bindBufferMemoryInfo = {
	.sType = VK_STRUCTURE_TYPE_BIND_BUFFER_MEMORY_INFO,
	.pNext = nullptr,
	.buffer = *buffer,
	.memory = *bufferMemory,
	.memoryOffset = 0
    };
    result = vkBindBufferMemory2(device, 1, &bindBufferMemoryInfo);
    assert(result == VK_SUCCESS);
}

void recreateSwapChain(VkPhysicalDevice physicalDevice,
		       VkDevice device,
		       VkSurfaceKHR *surface,
		       GLFWwindow *window,
		       VkSwapchainKHR *swapChain,
		       VkExtent2D *imageExtent,
		       uint32_t *imageCount,
		       VkSurfaceFormatKHR *surfaceFormat,
		       VkSampleCountFlags msaaSamples,
		       VkImage *colorImage,
		       VkImageView *colorImageView,
		       VkDeviceMemory *colorImageMemory,
		       VkImage **images,
		       VkImageView **imageViews)
{
    VkResult result;
    result = vkDeviceWaitIdle(device);
    assert(result == VK_SUCCESS);

    vkDestroyImageView(device, *colorImageView, nullptr);
    vkDestroyImage(device, *colorImage, nullptr);
    vkFreeMemory(device, *colorImageMemory, nullptr);

    for (uint32_t i = 0; i < *imageCount; ++i) {
	vkDestroyImageView(device, (*imageViews)[i], nullptr);
    }
    free(*imageViews);
    *imageViews = nullptr;
	
    free(*images);
    *images = nullptr;
	
    vkDestroySwapchainKHR(device, *swapChain, nullptr);
    *swapChain = VK_NULL_HANDLE;

    createSwapChain(physicalDevice,
		    device,
		    surface,
		    window,
		    swapChain,
		    imageExtent,
		    imageCount,
		    surfaceFormat,
		    images,
		    imageViews);
    
    createColorResources(physicalDevice,
			 device,
			 *imageExtent,
			 *surfaceFormat,
			 msaaSamples,
			 colorImage,
			 colorImageView,
			 colorImageMemory);
}

void createColorResources(VkPhysicalDevice physicalDevice,
			  VkDevice device,
			  VkExtent2D imageExtent,
			  VkSurfaceFormatKHR surfaceFormat,
			  VkSampleCountFlags msaaSamples,
			  VkImage *colorImage,
			  VkImageView *colorImageView,
			  VkDeviceMemory *colorImageMemory)
{
    VkResult result;
    VkMemoryRequirements2 memoryRequirements = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2,
	.pNext = nullptr,
	.memoryRequirements = {}
    };
        
    VkPhysicalDeviceMemoryProperties2 memoryProperties = {
	.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2,
	.pNext = nullptr,
	.memoryProperties = {}
    };

    VkImageCreateInfo colorImageInfo = {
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
    
    result = vkCreateImage(device, &colorImageInfo, nullptr, colorImage);
    assert(result == VK_SUCCESS);

    VkImageMemoryRequirementsInfo2 imageRequirementsInfo = {
	.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2,
	.pNext = nullptr,
	.image = *colorImage
    };

    vkGetImageMemoryRequirements2(device, &imageRequirementsInfo, &memoryRequirements);
    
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
    
    VkMemoryAllocateInfo allocateInfo = {
	.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
	.pNext = nullptr,
	.allocationSize = memoryRequirements.memoryRequirements.size,
	.memoryTypeIndex = memoryIndex
    };
    
    result = vkAllocateMemory(device, &allocateInfo, nullptr, colorImageMemory);
    assert(result == VK_SUCCESS);

    VkBindImageMemoryInfo bindImageMemoryInfo = {
	.sType = VK_STRUCTURE_TYPE_BIND_IMAGE_MEMORY_INFO,
	.pNext = nullptr,
	.image = *colorImage,
	.memory = *colorImageMemory,
	.memoryOffset = 0,
    };
    result = vkBindImageMemory2(device, 1, &bindImageMemoryInfo);
    assert(result == VK_SUCCESS);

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
    
    imageViewInfo.image = *colorImage;
    result = vkCreateImageView(device, &imageViewInfo, nullptr, colorImageView);
    assert(result == VK_SUCCESS);
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    printf("Framebuffer resized: %d x %d\n", width, height);
    Context *context = glfwGetWindowUserPointer(window);
    context->framebufferResized = true;
}
