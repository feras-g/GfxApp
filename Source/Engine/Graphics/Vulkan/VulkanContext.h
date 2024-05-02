#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#include <Engine/Graphics/Vulkan/CommonIncludes.h>

#include <unordered_set>
#include <string>
#include <span>

struct VulkanContext
{
	static constexpr uint32_t VK_API_VERSION = VK_MAKE_VERSION(1, 3, 1);

	VkDevice device = VK_NULL_HANDLE;
	VkInstance instance = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	VkPhysicalDeviceLimits limits = {};
	VkPhysicalDeviceProperties physicalDeviceProperties = {};
	VkPhysicalDeviceFeatures2 physicalDeviceFeatures = {};

	/* Queue */
	enum QueueFamily { graphics, compute, transfer, count };
	float defaultQueuePriority = 1.0;
	uint32_t queueFamilyIndices[3];
	VkQueue graphicsQueue = VK_NULL_HANDLE;
	VkQueue computeQueue = VK_NULL_HANDLE;
	VkQueue transferQueue = VK_NULL_HANDLE;

	/* Utils */
	uint32_t findMemoryType(uint32_t memory_type_bits, VkMemoryPropertyFlags memory_properties);
	int  getQueueFamilyIndex(VkQueueFlagBits queueFamily, std::span<VkQueueFamilyProperties> queueFamilyProperties);
	void loadFunctionPointers(VkDevice Device);
	void setInstanceExtensionsAndLayers(std::vector<const char*>& enabledInstanceLayers, std::vector<const char*>& enabledInstanceExtensions);
	void setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supportedPhysicalDeviceExtensions, std::vector<const char*>& enabledPhysicalDeviceExtensions);

	/* Function pointers */
	PFN_vkCmdBeginDebugUtilsLabelEXT	fpCmdBeginDebugUtilsLabelEXT = nullptr;
	PFN_vkCmdEndDebugUtilsLabelEXT		fpCmdEndDebugUtilsLabelEXT = nullptr;
	PFN_vkCmdInsertDebugUtilsLabelEXT	fpCmdInsertDebugUtilsLabelEXT = nullptr;
	PFN_vkSetDebugUtilsObjectNameEXT	fpSetDebugUtilsObjectNameEXT = nullptr;
};

#endif // ENGINE_CONFIG_VULKAN