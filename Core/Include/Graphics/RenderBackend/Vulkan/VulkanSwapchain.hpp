#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANSWAPCHAIN_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANSWAPCHAIN_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"
#include "Core/Include/Graphics/RenderBackend/Vulkan/VulkanDevice.hpp"

struct VulkanSwapchain : GraphicsResourceImpl
{
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	std::vector<VkImage> images;
	std::vector<VkImageView> imageViews;
	uint32_t acquiredImageIndex = 0;

	uint32_t width = 1;
	uint32_t height = 1;

	void Destroy(const RenderBackendContext& context) final override
	{
		const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);

		if (swapchain != VK_NULL_HANDLE)
		{
			for (uint32_t i = 0; i < imageViews.size(); i++)
			{
				vkDestroyImageView(vulkanContext.device, imageViews[i], nullptr);
			}
			imageViews.clear();
			vkDestroySwapchainKHR(vulkanContext.device, swapchain, nullptr);
			swapchain = VK_NULL_HANDLE;
		}

		if (surface != VK_NULL_HANDLE)
		{
			vkDestroySurfaceKHR(vulkanContext.instance, surface, nullptr);
			surface = VK_NULL_HANDLE;
		}
	}
};

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANSWAPCHAIN_HPP
