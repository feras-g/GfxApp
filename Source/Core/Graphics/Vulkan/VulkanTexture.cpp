#include "VulkanTexture.h"

#include <Core/Graphics/Vulkan/VulkanRenderBackend.h>

void VulkanTexture::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyImage(device, image, nullptr);
	vkDestroyImageView(device, imageView, nullptr);

	for (int i = 0; i < kMaxMipLevels; i++)
	{
		if (mipLevelImageView[i] == VK_NULL_HANDLE)
		{
			break;
		}

		vkDestroyImageView(device, mipLevelImageView[i], nullptr);
	}

	vkFreeMemory(device, memory, nullptr);
	image = VK_NULL_HANDLE;
	memory = VK_NULL_HANDLE;
	imageView = VK_NULL_HANDLE;
}
