#ifndef L_GLFW_H_
#define L_GLFW_H_

#if defined(GLFW_IMPLEMENTATION)
    constexpr uint32_t width = 1920;
    constexpr uint32_t height = 1080;
    constexpr uint32_t rate = 165;

    void errorCallback(int errorCode, const char *description);
    void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);
    bool createWindow(Context *context)
    {
	Glfw *glfw = context->glfw;
	glfwSetErrorCallback(errorCallback);
	if (!glfwInit()) {
	    logMessage(POP_ERROR, "Failed to initialize GLFW\n");
	    return false;
	}
	glfw->initialized = true;
	logMessage(POP_INFO, "GLFW initialized\n");
	
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_REFRESH_RATE, rate);

	glfw->window = glfwCreateWindow(width, height, "vulkan", nullptr, nullptr);
	if (!glfw->window) {
	    glfwTerminate();
	    logMessage(POP_ERROR, "Failed to create GLFW window\n");
	    return false;
	}
	logMessage(POP_INFO, "Glfw window Created\n");
	glfwSetKeyCallback(glfw->window, keyCallback);
	return true;
    }

    void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods) 
    {
	(void)scancode;
	if (((key == GLFW_KEY_C && (mods & GLFW_MOD_CONTROL)) || key == GLFW_KEY_ESCAPE) && action == GLFW_PRESS) {
	    glfwSetWindowShouldClose(window, GLFW_TRUE);
	}
    }

    void errorCallback(int errorCode, const char *description)
    {
	logMessage(POP_ERROR, "GLFW Error [%d]: %s\n", errorCode, description);
    }
#endif
    
#endif
