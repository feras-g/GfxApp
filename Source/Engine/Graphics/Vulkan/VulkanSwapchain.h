#pragma once

#ifdef ENGINE_CONFIG_VULKAN
#include <Engine/Graphics/Vulkan/CommonIncludes.h>

namespace vk
{
	class Swapchain
	{
	public:
		void create(vk::Device device, WindowHandle window_handle, SwapchainDesc desc);
		~Swapchain();
	protected:
		VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
		VkSurfaceKHR m_surface = VK_NULL_HANDLE;
	};
}

#endif // ENGINE_CONFIG_VULKAN