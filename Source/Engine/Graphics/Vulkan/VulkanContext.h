#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/Graphics/Vulkan/CommonIncludes.h>
#include <Engine/Graphics/GraphicsBackend.h>

#include <unordered_set>
#include <string>
#include <span>
#include <array>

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
	float defaultQueuePriority = 1.0;
	std::array<uint32_t, QueueFamily::COUNT> queueFamilyIndices;

	/* Queues indexed by queue family */
	std::array<VkQueue, QueueFamily::COUNT> queue;

	/* Utils */
	uint32_t findMemoryType(uint32_t memory_type_bits, VkMemoryPropertyFlags memory_properties);
	int  getQueueFamilyIndex(VkQueueFlagBits queueFamily, std::span<VkQueueFamilyProperties> queueFamilyProperties);
	void loadFunctionPointers();
	bool setInstanceExtensionsAndLayers(std::vector<const char*>& enabledInstanceLayers, std::vector<const char*>& enabledInstanceExtensions);
	void setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supportedPhysicalDeviceExtensions, std::vector<const char*>& enabledPhysicalDeviceExtensions);

	/* Function pointers */
	PFN_vkCmdBeginDebugUtilsLabelEXT	 fpCmdBeginDebugUtilsLabelEXT = VK_NULL_HANDLE;
	PFN_vkCmdEndDebugUtilsLabelEXT		 fpCmdEndDebugUtilsLabelEXT = VK_NULL_HANDLE;
	PFN_vkCmdInsertDebugUtilsLabelEXT	 fpCmdInsertDebugUtilsLabelEXT = VK_NULL_HANDLE;
	PFN_vkSetDebugUtilsObjectNameEXT	 fpSetDebugUtilsObjectNameEXT = VK_NULL_HANDLE;
	PFN_vkCreateDebugUtilsMessengerEXT   fpCreateDebugUtilsMessengerEXT = VK_NULL_HANDLE;
	PFN_vkDestroyDebugUtilsMessengerEXT  fpDestroyDebugUtilsMessengerEXT = VK_NULL_HANDLE;
};

#endif // ENGINE_PLATFORM_VULKAN