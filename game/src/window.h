#ifndef L_WINDOW_H_
#define L_WINDOW_H_

#include "common.h"

void initWindow(Vulkan *vulkan, Context *context);
void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);
void framebufferSizeCallback(GLFWwindow *window, int width, int height);

#if defined(WINDOW_IMPLEMENTATION)
    void initWindow(Vulkan *vulkan, Context *context)
    {
        /* =================================================================================== */
        
        typeof(vulkan->window) *window = &vulkan->window;
        
        /* =================================================================================== */
        assert(glfwInit() == GLFW_TRUE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        *window = glfwCreateWindow(WIDTH, HEIGHT, "vulkan", nullptr, nullptr);
        assert(*window != nullptr);
        glfwSetKeyCallback(*window, keyCallback);
        glfwSetWindowUserPointer(*window, context);
        glfwSetFramebufferSizeCallback(*window, framebufferSizeCallback);
    }

    void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
    {
        (void)scancode;
        if (((key == GLFW_KEY_C && (mods == GLFW_MOD_CONTROL)) || key == GLFW_KEY_ESCAPE) && action == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        if (action == GLFW_PRESS) {
            const char* keyName = glfwGetKeyName(key, scancode);
            if (keyName) printf("%s\n", keyName);
            fflush(stdout);
        }
    }

    void framebufferSizeCallback(GLFWwindow *window, int width, int height)
    {
        printf("# Framebuffer resized: [%d x %d]\n", width, height);
        fflush(stdout);
        Context *context = glfwGetWindowUserPointer(window);
        context->framebufferResized = true;
    }
#endif
#endif
