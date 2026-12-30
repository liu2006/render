#define INSTANCE_IMPLEMENTATION
#define PHYSICAL_DEVICE_IMPLEMENTATION
#define DEVICE_IMPLEMENTATION
#define SWAPCHAIN_IMPLEMENTATION
#define BUFFER_IMPLEMENTATION
#define VERTEX_BUFFER_IMPLEMENTATION
#define PIPELINE_IMPLEMENTATION
#define COLOR_RESOUCES_IMPLEMENTATION
#define COMMAND_POOL_IMPLEMENTATION
#define SEMAPHORES_IMPLEMENTATION
#define DRAW_IMPLEMENTATION
#define CLEANUP_IMPLEMENTATION
#define WINDOW_IMPLEMENTATION

#include "mash.h"
#include "window.h"
#include "instance.h"
#include "physicalDevice.h"
#include "device.h"
#include "swapChain.h"
#include "colorResources.h"
#include "commandPool.h"
#include "buffer.h"
#include "vertexBuffer.h"
#include "pipeline.h"
#include "semaphores.h"
#include "draw.h"
#include "cleanup.h"

int main(int argc, char **argv)
{
    /* =================================================================================== */

    (void)argc;
    (void)argv;

    /* if (argc != 2) { */
    /*  fprintf(stderr, "Usage: %s <shader-file>\n", argv[0]); */
    /*  return 1; */
    /* } */

    /* =================================================================================== */

    struct timespec startTime, currentTime;
    clock_gettime(CLOCK_MONOTONIC, &startTime);

    /* =================================================================================== */

    Vulkan vulkan = {};
    Context context = {};
    
    /* =================================================================================== */

    initWindow(&vulkan, &context);
    createInstance(&vulkan);
    pickPhysicalDevice(&vulkan);
    createDevice(&vulkan);
    createSwapChain(&vulkan);
    createColorResources(&vulkan);
    createCommandPool(&vulkan);
    createVertexBuffer(&vulkan);
    createPipeline(&vulkan);
    createSemaphores(&vulkan);
     
    /* =================================================================================== */

    clock_gettime(CLOCK_MONOTONIC, &currentTime);
    float elapsed = (currentTime.tv_sec - startTime.tv_sec) + (currentTime.tv_nsec - startTime.tv_nsec) * 1e-9;
    printf("- Vulkan initialization: %.3f seconds\n", elapsed);

    /* =================================================================================== */

    while (!glfwWindowShouldClose(vulkan.window)) {
        glfwPollEvents();
        draw(&vulkan, &context);
    }

    /* =================================================================================== */
    cleanup(&vulkan);
    return 0;
}
