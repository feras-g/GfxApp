#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/Vulkan/CommonIncludes.h>

struct VulkanDescriptorSet : IGraphicsApiResourceWrapper
{
	VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
	void destroy() final override;
};

struct VulkanDescriptorSetLayout : IGraphicsApiResourceWrapper
{
	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	std::vector<VkDescriptorSetLayoutBinding> bindings;
	void destroy() final override;
};

struct VulkanDescriptorPool : IGraphicsApiResourceWrapper
{
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	std::vector<VkDescriptorPoolSize> descriptorPoolSizes;
	void destroy() final override;
};


#endif // ENGINE_PLATFORM_VULKAN