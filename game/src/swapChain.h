#ifndef L_SWAPCHAIN_H_
#define L_SWAPCHAIN_H_

#include "common.h"
#include "colorResources.h"

void createSwapChain(Vulkan *vulkan);
void recreateSwapChain(Vulkan *vulkan);

#if defined(SWAPCHAIN_IMPLEMENTATION)
    void createSwapChain(Vulkan *vulkan)
    {
        /* =================================================================================== */
        
        VkResult result = VK_SUCCESS;
        typeof(vulkan->physicalDevice) physicalDevice = vulkan->physicalDevice;
        typeof(vulkan->device) device = vulkan->device;
        typeof(vulkan->surface) surface = vulkan->surface;
        typeof(vulkan->window) window = vulkan->window;
        
        /* =================================================================================== */
        
        typeof(vulkan->swapChain) *swapChain = &vulkan->swapChain;
        typeof(vulkan->imageExtent) *imageExtent = &vulkan->imageExtent;
        typeof(vulkan->imageCount) *imageCount = &vulkan->imageCount;
        typeof(vulkan->surfaceFormat) *surfaceFormat = &vulkan->surfaceFormat;
        typeof(*vulkan->images) **images = &vulkan->images;
        typeof(*vulkan->imageViews) **imageViews = &vulkan->imageViews;
        
        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        
        /* =================================================================================== */
        
        result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);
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
        result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, nullptr);
        assert(result == VK_SUCCESS);
    
        VkSurfaceFormatKHR *surfaceFormats = malloc(sizeof(*surfaceFormats) * surfaceFormatCount);
        assert(surfaceFormats);
    
        result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, surfaceFormats);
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
            .surface = surface,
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

    void recreateSwapChain(Vulkan *vulkan)
    {
        VkResult result;
        typeof(vulkan->device) *device = &vulkan->device;
        typeof(vulkan->swapChain) *swapChain = &vulkan->swapChain;
        typeof(vulkan->images) *images = &vulkan->images;
        typeof(vulkan->imageCount) *imageCount = &vulkan->imageCount;
        typeof(vulkan->imageViews) *imageViews = &vulkan->imageViews;
        typeof(vulkan->colorImage) *colorImage = &vulkan->colorImage;
        typeof(vulkan->colorImageView) *colorImageView = &vulkan->colorImageView;
        typeof(vulkan->colorImageMemory) *colorImageMemory = &vulkan->colorImageMemory;
    
        /* =================================================================================== */
    
        result = vkDeviceWaitIdle(*device);
        assert(result == VK_SUCCESS);

        vkDestroyImageView(*device, *colorImageView, nullptr);
        vkDestroyImage(*device, *colorImage, nullptr);
        vkFreeMemory(*device, *colorImageMemory, nullptr);

        for (uint32_t i = 0; i < *imageCount; ++i) {
            vkDestroyImageView(*device, (*imageViews)[i], nullptr);
        }
    
        free(*imageViews);
        *imageViews = nullptr;
        
        free(*images);
        *images = nullptr;
    
        vkDestroySwapchainKHR(*device, *swapChain, nullptr);
        *swapChain = VK_NULL_HANDLE;

        createSwapChain(vulkan);
        createColorResources(vulkan);
    }
#endif
#endif

