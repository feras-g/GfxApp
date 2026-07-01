#include "Graphics/RenderBackend/Vulkan/VulkanTexture.hpp"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.hpp"

void VulkanTexture::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);

	if (imageView)
	{
		vkDestroyImageView(vulkanContext.device, imageView, nullptr);
		imageView = VK_NULL_HANDLE;
	}

	for (int i = 0; i < kMaxMipLevels; i++)
	{
		if (mipLevelImageView[i] != VK_NULL_HANDLE)
		{
			vkDestroyImageView(vulkanContext.device, mipLevelImageView[i], nullptr);
			mipLevelImageView[i] = VK_NULL_HANDLE;
		}
	}

	if (image)
	{
		vkDestroyImage(vulkanContext.device, image, nullptr);
		image = VK_NULL_HANDLE;
	}

	if (memory)
	{
		vkFreeMemory(vulkanContext.device, memory, nullptr);
		memory = VK_NULL_HANDLE;
	}

}
