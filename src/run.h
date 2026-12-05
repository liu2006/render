#ifndef L_RUN_H_
#define L_RUN_H_

#if defined(RUN_IMPLEMENTATION)
    bool run(Context *context) {
	if (!createWindow(context)) goto clean;
	if (createInstance(context) != VK_SUCCESS) goto clean;
	if (pickPhysicalDevice(context) != VK_SUCCESS) goto clean;
	if (createLogicalDevice(context) != VK_SUCCESS) goto clean;
	if (createSwapChain(context) != VK_SUCCESS) goto clean;
	if (createCommandPool(context) != VK_SUCCESS) goto clean;
	if (createVertexBuffer(context) != VK_SUCCESS) goto clean;
	if (createIndexBuffer(context) != VK_SUCCESS) goto clean;
	if (createPipeline(context) != VK_SUCCESS) goto clean;
	if (recordCommandBuffer(context) != VK_SUCCESS) goto clean;
	return true; 
 clean:
	cleanup(context);
	return false;
    }
#endif

#endif

