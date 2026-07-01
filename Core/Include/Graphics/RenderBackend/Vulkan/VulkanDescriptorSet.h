#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.h"

#include <vector>

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

class RenderBackendContext;

struct VulkanDescriptorSet : GraphicsResourceImpl
{
	VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
	void Destroy(const RenderBackendContext& context) final override;
};

struct VulkanDescriptorSetLayout : GraphicsResourceImpl
{
	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	std::vector<VkDescriptorSetLayoutBinding> bindings;
	void Destroy(const RenderBackendContext& context) final override;
};

struct VulkanDescriptorPool : GraphicsResourceImpl
{
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	std::vector<VkDescriptorPoolSize> descriptorPoolSizes;
	void Destroy(const RenderBackendContext& context) final override;
};


#endif // ENGINE_PLATFORM_VULKAN