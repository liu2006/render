#ifndef L_COMMON_H_
#define L_COMMON_H_

#define _POSIX_C_SOURCE 200809L

#define API_VERSION(v)							\
    do {								\
	uint32_t major = VK_API_VERSION_MAJOR(v);			\
	uint32_t minor = VK_API_VERSION_MINOR(v);			\
	uint32_t patch = VK_API_VERSION_PATCH(v);			\
	printf("- Vulkan api version: %d.%d.%d\n", major, minor, patch); \
    } while (0)

#define ARRAY_SIZE(a) (sizeof(a) / sizeof(*a))

#define DEVICE_EXTENSIONS {			\
	"VK_KHR_swapchain"			\
    }

#define LAYERS {				\
	"VK_LAYER_KHRONOS_validation"		\
    }

#include <unistd.h>
#include <vulkan/vulkan.h>
#include <time.h>
#include <GLFW/glfw3.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>
#include <sys/wait.h>

typedef struct Context {
    bool framebufferResized;
} Context;

typedef struct Vulkan {
    GLFWwindow *window;
    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice physicalDevice;
    VkSampleCountFlags msaaSamples;
    VkDevice device;
    VkQueue graphicsQueue;
    uint32_t graphicsQueueIndex;
    VkSwapchainKHR swapChain;
    VkExtent2D imageExtent;
    uint32_t imageCount;
    VkSurfaceFormatKHR surfaceFormat;
    VkImage *images;
    VkImageView *imageViews;
    VkImage colorImage;
    VkImageView colorImageView;
    VkDeviceMemory colorImageMemory;
    VkCommandPool commandPool;
    VkCommandBuffer *commandBuffers;
    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;
    VkPipeline graphicsPipeline;
    VkShaderModule shaderModule;
    VkPipelineLayout pipelineLayout;
    VkFence *fences;
    VkSemaphore *presentSemaphores;
    VkSemaphore *renderSemaphores;
} Vulkan;

constexpr int WIDTH = 1920;
constexpr int HEIGHT = 1080;
constexpr uint32_t FRAMES_IN_FLIGHT = 2;
constexpr uint32_t IMAGE_COUNT = 2;

#endif
