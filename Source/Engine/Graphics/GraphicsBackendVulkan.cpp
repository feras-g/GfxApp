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
	// Cast generic swapchain to vulkan specific swapchain
	std::unique_ptr<VulkanSwapchain> vulkanSwapchain { static_cast<VulkanSwapchain*>(swapchainDesc->gfx_api_object.release()) };
	if (createSwapchainVulkan(swapchainDesc, vulkanSwapchain.get(), window) == false)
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
		VkSurfaceCapabilitiesKHR surface_caps;
		res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_device.physicalDevice, vkSwapchain->surface, &surface_caps);
		ENGINE_ASSERT(res == VK_SUCCESS);

		if (res == VK_SUCCESS)
		{
			uint32_t imageCount = std::max(swapchainDesc->bufferCount, surface_caps.maxImageCount);

			VkSwapchainCreateInfoKHR create_info = {};
			create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
			create_info.imageExtent.width = swapchainDesc->width;
			create_info.imageExtent.height = swapchainDesc->height;
			create_info.imageFormat = ConvertFormat(swapchainDesc->format);

			vkCreateSwapchainKHR(m_device, &create_info, nullptr, &vkSwapchain->swapchain);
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
