#ifdef ENGINE_CONFIG_VULKAN

#include "VulkanSwapchain.h"

#include <Engine/Graphics/GraphicsBackendVulkan.h>
#include <Engine/Util/Assert.hpp>

void vk::Swapchain::create(vk::Device device, WindowHandle windowHandle, SwapchainDesc desc)
{
	VkResult res = VK_ERROR_UNKNOWN;
	if (m_surface == VK_NULL_HANDLE)
	{
#ifdef _WIN32
		VkWin32SurfaceCreateInfoKHR create_info = {};
		create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
		create_info.hinstance = GetModuleHandle(nullptr);
		create_info.hwnd = windowHandle;
		res = vkCreateWin32SurfaceKHR(device.instance, &create_info, nullptr, &m_surface);
#endif // _WIN32
	}

	ENGINE_ASSERT(res == VK_SUCCESS);

	//{
	//	VkSurfaceCapabilitiesKHR surface_caps;
	//	res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device.physicalDevice, m_surface, &surface_caps);

	//	if (res == VK_SUCCESS)
	//	{
	//		uint32_t imageCount = std::max(desc.bufferCount, surface_caps.maxImageCount);

	//		VkSwapchainCreateInfoKHR create_info = {};
	//		create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	//		create_info.imageExtent.width = desc.width;
	//		create_info.imageExtent.height = desc.height;
	//		create_info.imageFormat = ConvertFormat(desc.format);


	//		vkCreateSwapchainKHR(device, &create_info, nullptr, &m_swapchain);
	//	}

	//}

}

vk::Swapchain::~Swapchain()
{
}

#endif // ENGINE_CONFIG_VULKAN