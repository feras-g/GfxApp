#ifdef ENGINE_CONFIG_VULKAN

#include "VulkanSwapchain.h"

#include <Engine/Graphics/GraphicsBackendVulkan.h>

void vk::Swapchain::create(vk::Device device, WindowHandle windowHandle, SwapchainDesc desc)
{
	if (m_surface == VK_NULL_HANDLE)
	{
#ifdef _WIN32
		VkWin32SurfaceCreateInfoKHR create_info = {};
		create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
		create_info.hinstance = GetModuleHandle(nullptr);
		create_info.hwnd = windowHandle;
		VkResult res = vkCreateWin32SurfaceKHR(device.instance, &create_info, nullptr, &m_surface);
#endif // _WIN32
	}


	VkSwapchainCreateInfoKHR create_info = {};
	create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	create_info.imageExtent.width = desc.width;
	create_info.imageExtent.height = desc.height;
	create_info.imageFormat = ConvertFormat(desc.format);
	
	vkCreateSwapchainKHR(device, &create_info, nullptr, &m_swapchain);
}

vk::Swapchain::~Swapchain()
{
}

#endif // ENGINE_CONFIG_VULKAN