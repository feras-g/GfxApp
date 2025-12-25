#include "Graphics/RenderBackend/Vulkan/VulkanTexture.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanTexture::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;

	if (imageView)
	{
		vkDestroyImageView(device, imageView, nullptr);
		imageView = VK_NULL_HANDLE;
	}

	for (int i = 0; i < kMaxMipLevels; i++)
	{
		if (mipLevelImageView[i] != VK_NULL_HANDLE)
		{
			vkDestroyImageView(device, mipLevelImageView[i], nullptr);
			mipLevelImageView[i] = VK_NULL_HANDLE;
		}
	}

	if (image)
	{
		vkDestroyImage(device, image, nullptr);
		image = VK_NULL_HANDLE;
	}

	if (memory)
	{
		vkFreeMemory(device, memory, nullptr);
		memory = VK_NULL_HANDLE;
	}

}
