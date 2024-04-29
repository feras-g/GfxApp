#ifdef ENGINE_CONFIG_VULKAN
#include "GraphicsBackendVulkan.h"
#include <Engine/Util/Assert.hpp>

#include <stdio.h>
#include <memory>

bool GraphicsBackendVulkan::init()
{
    if (m_device.init() == VK_SUCCESS)
    {
        printf("Initialized Vulkan Graphics Backend\n");
        return true;
    }

    return false;
}

bool GraphicsBackendVulkan::createSwapchain(Swapchain* swapchainDesc, WindowHandle window)
{
	VulkanSwapchain* vulkanSwapchain = new VulkanSwapchain;

	if (createSwapchainVulkan(swapchainDesc, vulkanSwapchain, window) == false)
	{
		return false;
	}

	swapchainDesc->gfx_api_object = vulkanSwapchain;

    return true;
}

bool GraphicsBackendVulkan::createSwapchainVulkan(Swapchain* swapchainDesc, VulkanSwapchain* vkSwapchain, WindowHandle window)
{
	// create vulkan swapchain
	VkResult res = VK_ERROR_UNKNOWN;

	if (vkSwapchain->surface == VK_NULL_HANDLE)
	{
#ifdef _WIN32
		VkWin32SurfaceCreateInfoKHR create_info = {};
		create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
		create_info.hinstance = GetModuleHandle(nullptr);
		create_info.hwnd = window;
		res = vkCreateWin32SurfaceKHR(m_device.instance, &create_info, nullptr, &vkSwapchain->surface);
		ENGINE_ASSERT(res == VK_SUCCESS);
#endif // _WIN32
	}


	{
		VkSurfaceCapabilitiesKHR surfaceCapabilities;
		res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_device.physicalDevice, vkSwapchain->surface, &surfaceCapabilities);
		ENGINE_ASSERT(res == VK_SUCCESS);

		if (res == VK_SUCCESS)
		{
			uint32_t imageCount = std::max(swapchainDesc->bufferCount, surfaceCapabilities.minImageCount);

			VkSwapchainCreateInfoKHR createInfo = {};
			createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
			createInfo.surface = vkSwapchain->surface;
			createInfo.minImageCount = imageCount;
			createInfo.imageFormat = ConvertFormat(swapchainDesc->format);
			createInfo.imageColorSpace = ConvertColorSpace(swapchainDesc->colorSpace);
			createInfo.imageExtent.width = swapchainDesc->width;
			createInfo.imageExtent.height = swapchainDesc->height;
			createInfo.imageArrayLayers = 1;
			createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
			createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			createInfo.preTransform = surfaceCapabilities.currentTransform;
			createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
			createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
			createInfo.clipped = VK_TRUE;
			createInfo.oldSwapchain = vkSwapchain->swapchain;

			if (createInfo.oldSwapchain != VK_NULL_HANDLE)
			{
				vkDestroySwapchainKHR(m_device, vkSwapchain->swapchain, nullptr);
			}

			res = vkCreateSwapchainKHR(m_device, &createInfo, nullptr, &vkSwapchain->swapchain);
			ENGINE_ASSERT(res == VK_SUCCESS);

			// Get presentable images
			uint32_t image_count;
			res = vkGetSwapchainImagesKHR(m_device, vkSwapchain->swapchain, &image_count, nullptr);
			ENGINE_ASSERT(res == VK_SUCCESS);

			vkSwapchain->presentableImages.resize(image_count);
			res = vkGetSwapchainImagesKHR(m_device, vkSwapchain->swapchain, &image_count, vkSwapchain->presentableImages.data());
			ENGINE_ASSERT(res == VK_SUCCESS);

			// Create semaphores
			if (not vkSwapchain->acquireNextImageSemaphores.empty())
			{
				// Signaled by vkAcquireNextImageKHR when a presentable image is acquired
				vkSwapchain->acquireNextImageSemaphores.resize(vkSwapchain->presentableImages.size());
				for (size_t i = 0; i < vkSwapchain->presentableImages.size(); i++)
				{
					VkSemaphoreCreateInfo semaphoreCreateInfo = {};
					semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
					vkCreateSemaphore(m_device, &semaphoreCreateInfo, nullptr, &vkSwapchain->acquireNextImageSemaphores[i]);
				}
			}
		}
		else
		{
			return false;
		}

	}

	return res == VK_SUCCESS;
}

GraphicsBackendVulkan::~GraphicsBackendVulkan()
{
}

#endif ENGINE_CONFIG_VULKAN // ENGINE_CONFIG_VULKAN
