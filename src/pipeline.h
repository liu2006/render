#ifndef L_PIPELINE_H_
#define L_PIPELINE_H_

#if defined(PIPELINE_IMPLEMENTATION)
    constexpr size_t pathMax = 256;
    bool readShaderFile(const char *fpath, uint32_t **code, size_t *codeSize);

    int createPipeline(Context *context) 
    {	
	Vulkan *vulkan = context->vulkan;
	PhysicalDevice *physicalDevice = context->physicalDevice;
	SwapChain *swapChain = context->swapChain;
	
	uint32_t *code = nullptr;	
	size_t codeSize = 0;
	
	char cwd[pathMax];
	if (!getcwd(cwd, sizeof(cwd))) {
	    vulkan->result = VK_ERROR_UNKNOWN;
	    logMessage(POP_ERROR, "Failed to get current working directory: %s\n", strerror(errno));
	    goto clean;
	}
	
	char fpath[pathMax];
	if (snprintf(fpath, sizeof(fpath), "%s/shaders/slang.spv", cwd) < 0) {
	    vulkan->result = VK_ERROR_UNKNOWN;
	    logMessage(POP_ERROR, "Failed to format file path: %s\n", strerror(errno));
	    goto clean;
	}

	if (!readShaderFile(fpath, &code, &codeSize)) goto clean;

	const VkShaderModuleCreateInfo shaderModuleInfo = {
	    .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .codeSize = codeSize,
	    .pCode = code
	};
	vulkan->result = vkCreateShaderModule(vulkan->device,&shaderModuleInfo, nullptr, &vulkan->shaderModule);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create shader module [%d]\n", vulkan->result);
	    goto clean;
	}
	const VkPipelineShaderStageCreateInfo vertShaderStageInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .stage = VK_SHADER_STAGE_VERTEX_BIT,
	    .module = vulkan->shaderModule,
	    .pName = "vertMain",
	    .pSpecializationInfo = nullptr
	};
	const VkPipelineShaderStageCreateInfo fragShaderStageInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
	    .module = vulkan->shaderModule,
	    .pName = "fragMain",
	    .pSpecializationInfo = nullptr
	};
	const VkPipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

	const VkVertexInputBindingDescription vertexInputBindingDescription = {
	    .binding = 0,
	    .stride = sizeof(Vertex),
	    .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
	};
	const VkVertexInputAttributeDescription vertexInputAttributeDescriptions[2] = {
	    {
		.location = 0,
		.binding = 0,
		.format = VK_FORMAT_R32G32_SFLOAT,
		.offset = offsetof(Vertex, position),
	    }, 
	    {
		.location = 1,
		.binding = 0,
		.format = VK_FORMAT_R32G32B32_SFLOAT,
		.offset = offsetof(Vertex, color),
	    }
	};
	const VkPipelineVertexInputStateCreateInfo vertexInputInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .vertexBindingDescriptionCount = 1,
	    .pVertexBindingDescriptions = &vertexInputBindingDescription,
	    .vertexAttributeDescriptionCount = 2,
	    .pVertexAttributeDescriptions = vertexInputAttributeDescriptions
	};
	const VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
	    .primitiveRestartEnable = VK_FALSE,
	};
	const VkPipelineViewportStateCreateInfo viewportInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .viewportCount = 1,
	    .pViewports = &(const VkViewport){
		.x = 0.0f,
		.y = 0.0f,
		.width = (float)swapChain->surfaceExtent.width,
		.height = (float)swapChain->surfaceExtent.height,
		.minDepth = 0.0f,
		.maxDepth = 1.0f
	    },
	    .scissorCount = 1,
	    .pScissors = &(const VkRect2D){
		.offset = {
		    .x = 0,
		    .y = 0
		},
		.extent = {
		    .width = swapChain->surfaceExtent.width,
		    .height = swapChain->surfaceExtent.height
		}
	    }
	};
	const VkPipelineRasterizationStateCreateInfo rasterizationInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .depthClampEnable = VK_FALSE,
	    .rasterizerDiscardEnable = VK_FALSE,
	    .polygonMode = VK_POLYGON_MODE_FILL,
	    .cullMode = VK_CULL_MODE_BACK_BIT,
	    .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
	    .depthBiasEnable = VK_FALSE,
	    .depthBiasConstantFactor = 0.0f,
	    .depthBiasClamp = 0.0f,
	    .depthBiasSlopeFactor = 0.0f,
	    .lineWidth = 1.0f
	};
	const VkPipelineMultisampleStateCreateInfo multisampleInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .rasterizationSamples = physicalDevice->msaaSamples,
	    .sampleShadingEnable = VK_TRUE,
	    .minSampleShading = 1.0f,
	    .pSampleMask = nullptr,
	    .alphaToCoverageEnable = VK_FALSE,
	    .alphaToOneEnable = VK_FALSE
	};
	const VkPipelineColorBlendAttachmentState colorBlendAttachment = {
	    .blendEnable = VK_FALSE,
	    .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
	    .dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
	    .colorBlendOp = VK_BLEND_OP_ADD,
	    .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
	    .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
	    .alphaBlendOp = VK_BLEND_OP_ADD,
	    .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
		VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
	};
	const VkPipelineColorBlendStateCreateInfo colorBlendInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .logicOpEnable = VK_FALSE,
	    .logicOp = VK_LOGIC_OP_COPY,
	    .attachmentCount = 1,
	    .pAttachments = &colorBlendAttachment,
	    .blendConstants = { 1.0f, 1.0f, 1.0f, 1.0f }
	};
	const VkPipelineRenderingCreateInfo renderingInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
	    .pNext = nullptr,
	    .viewMask = 0,
	    .colorAttachmentCount = 1,
	    .pColorAttachmentFormats = &swapChain->format.format,
	    .depthAttachmentFormat = VK_FORMAT_UNDEFINED,
	    .stencilAttachmentFormat = VK_FORMAT_UNDEFINED,
	};
	const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
	const VkPipelineDynamicStateCreateInfo dynamicStateInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .dynamicStateCount = sizeof(dynamicStates) / sizeof(*dynamicStates),
	    .pDynamicStates = dynamicStates
	};
	const VkPipelineLayoutCreateInfo layoutInfo = {
	    .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
	    .pNext = nullptr,
	    .flags = 0,
	    .setLayoutCount = 0,
	    .pSetLayouts = nullptr,
	    .pushConstantRangeCount = 0,
	    .pPushConstantRanges = nullptr,
	};
	
	vulkan->result = vkCreatePipelineLayout(vulkan->device, &layoutInfo, nullptr, &vulkan->pipelineLayout);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create pipeline layout [%d]\n", vulkan->result);
	    goto clean;
	}
	const VkGraphicsPipelineCreateInfo graphicsPipelineInfo = {
	    .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
	    .pNext = &renderingInfo,
	    .flags = 0,
	    .stageCount = sizeof(shaderStages) / sizeof(shaderStages[0]),
	    .pStages = shaderStages,
	    .pVertexInputState = &vertexInputInfo,
	    .pInputAssemblyState = &inputAssemblyInfo,
	    .pTessellationState = nullptr,
	    .pViewportState = &viewportInfo,
	    .pRasterizationState = &rasterizationInfo,
	    .pMultisampleState = &multisampleInfo,
	    .pDepthStencilState = nullptr,
	    .pColorBlendState = &colorBlendInfo,
	    .pDynamicState = &dynamicStateInfo,
	    .layout = vulkan->pipelineLayout,
	    .renderPass = VK_NULL_HANDLE,
	    .subpass = 0,
	    .basePipelineHandle = VK_NULL_HANDLE,
	    .basePipelineIndex = -1
	};
	vulkan->result = vkCreateGraphicsPipelines(vulkan->device,
						   VK_NULL_HANDLE, 1, &graphicsPipelineInfo, nullptr, &vulkan->graphicsPipeline);
	if (vulkan->result != VK_SUCCESS) {
	    logMessage(POP_ERROR, "Failed to create graphics pipeline [%d]\n", vulkan->result);
	    goto clean;
	}
	vulkan->result = VK_SUCCESS;
	logMessage(POP_INFO, "Graphics pipeline created\n ");
 clean:
	free(code);
	return vulkan->result;
    }

    bool readShaderFile(const char *fpath, uint32_t **code, size_t *codeSize) {
	
	FILE *shaderFile = shaderFile = fopen(fpath, "rb");
	if (!shaderFile) {
	    logMessage(POP_ERROR, "Failed to open shader file\n");
	    return false;
	}
	if (fseek(shaderFile, 0, SEEK_END) != 0) {
	    fclose(shaderFile);
	    logMessage(POP_ERROR, "Failed to seek shader file\n");
	    return false;
	}
	long int pos = ftell(shaderFile);
	if (pos < 0) {
	    fclose(shaderFile);
	    logMessage(POP_ERROR, "Failed to get shader file size\n");
	    return false;
	}
	*codeSize = (size_t)pos;
	if (*codeSize % sizeof(**code) != 0 || *codeSize == 0) {
	    fclose(shaderFile);
	    logMessage(POP_ERROR, "Invalid SPIR-V file size\n");
	    return false;
	}
	*code = malloc(*codeSize);
	if (!*code) {
	    fclose(shaderFile);
	    logMessage(POP_ERROR, "Failed to malloc memory\n");
	    return false;
	}
	if (fseek(shaderFile, 0, SEEK_SET) != 0) {
	    fclose(shaderFile);
	    logMessage(POP_ERROR, "Failed to seek shader file\n");
	    return false;
	}
	size_t count = *codeSize / sizeof(**code);
	size_t readCount = fread(*code, sizeof(**code), count, shaderFile);
	if (readCount != count) {
	    fclose(shaderFile);
	    logMessage(POP_ERROR, "Failed to read shader file\n");
	    return false;
	}
	fclose(shaderFile);
	logMessage(POP_INFO, "Shader file loaded\n");
	return true;
    }
#endif

#endif
