#ifndef L_GLFW_H_
#define L_GLFW_H_


#if defined(GLFW_IMPLEMENTATION)
    enum {
	WINDOW_WIDTH = 1920,
	WINDOW_HEIGHT = 1080,
	WINDOW_RATE = 165
    };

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
	glfwWindowHint(GLFW_REFRESH_RATE, WINDOW_RATE);

	glfw->window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "vulkan", nullptr, nullptr);
	if (!glfw->window) {
	    logMessage(POP_ERROR, "Failed to create GLFW window\n");
	    glfwTerminate();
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
