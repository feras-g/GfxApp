#pragma once

#include <Engine/Graphics/Vulkan/CommonIncludes.h>
#ifdef ENGINE_CONFIG_VULKAN

namespace vk
{
	enum QueueFamily { graphics, compute, transfer, count };

	class Device
	{
	public:
		VkResult init();
		~Device();

		operator VkDevice() const { return m_device; }
		VkInstance instance;
		VkPhysicalDevice physicalDevice;
		VkPhysicalDeviceLimits limits = {};
	public:
		float defaultQueuePriority = 1.0;
		uint32_t queueFamilyIndices[3];
		VkQueue graphicsQueue = VK_NULL_HANDLE;
		VkQueue computeQueue = VK_NULL_HANDLE;
		VkQueue transferQueue = VK_NULL_HANDLE;
	public:
		uint32_t findMemoryType(uint32_t memory_type_bits, VkMemoryPropertyFlags memory_properties) const;
		void loadFunctionPointers(VkDevice Device);
	protected:
		VkDevice m_device = VK_NULL_HANDLE;
		VkPhysicalDeviceProperties physicalDeviceProperties = {};
		VkPhysicalDeviceFeatures2 physicalDeviceFeatures = {};

		PFN_vkCmdBeginDebugUtilsLabelEXT		fpCmdBeginDebugUtilsLabelEXT;
		PFN_vkCmdEndDebugUtilsLabelEXT		fpCmdEndDebugUtilsLabelEXT;
		PFN_vkCmdInsertDebugUtilsLabelEXT	fpCmdInsertDebugUtilsLabelEXT;
		PFN_vkSetDebugUtilsObjectNameEXT		fpSetDebugUtilsObjectNameEXT;
	};
}

#endif // ENGINE_CONFIG_VULKAN