#ifdef ENGINE_PLATFORM_VULKAN

#include "VulkanContext.h"

uint32_t VulkanContext::findMemoryType(uint32_t memory_type_bits, VkMemoryPropertyFlags memory_properties)
{
	VkPhysicalDeviceMemoryProperties device_mem_properties;
	vkGetPhysicalDeviceMemoryProperties(physicalDevice, &device_mem_properties);

	for (uint32_t i = 0; i < device_mem_properties.memoryTypeCount; i++)
	{
		if ((memory_type_bits & (1 << i) && (device_mem_properties.memoryTypes[i].propertyFlags & memory_properties) == memory_properties))
		{
			return i;
		}
	}

	return 0;
}

void VulkanContext::loadFunctionPointers(VkDevice Device)
{
	fpCmdBeginDebugUtilsLabelEXT = PFN_vkCmdBeginDebugUtilsLabelEXT(vkGetDeviceProcAddr(Device, "vkCmdBeginDebugUtilsLabelEXT"));
	fpCmdEndDebugUtilsLabelEXT = PFN_vkCmdEndDebugUtilsLabelEXT(vkGetDeviceProcAddr(Device, "vkCmdEndDebugUtilsLabelEXT"));
	fpCmdInsertDebugUtilsLabelEXT = PFN_vkCmdInsertDebugUtilsLabelEXT(vkGetDeviceProcAddr(Device, "vkCmdInsertDebugUtilsLabelEXT"));
	fpSetDebugUtilsObjectNameEXT = PFN_vkSetDebugUtilsObjectNameEXT(vkGetDeviceProcAddr(Device, "vkSetDebugUtilsObjectNameEXT"));
}
void VulkanContext::setInstanceExtensionsAndLayers(std::vector<const char*>& enabled_instance_layers, std::vector<const char*>& enabled_instance_extensions)
{
	enabled_instance_extensions =
	{
		"VK_KHR_surface",
#ifdef _WIN32
		"VK_KHR_win32_surface",
#endif // _WIN32
#ifdef ENGINE_BUILD_DEBUG /* ENGINE_BUILD_DEBUG */
		"VK_EXT_debug_utils",
		"VK_EXT_validation_features",
#endif // ENGINE_BUILD_DEBUG
	};

	enabled_instance_layers =
	{
#ifdef ENGINE_BUILD_DEBUG
		"VK_LAYER_KHRONOS_validation",
#endif // ENGINE_BUILD_DEBUG
		"VK_LAYER_LUNARG_monitor"
	};
}
void VulkanContext::setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supported_device_extensions, std::vector<const char*>& enabled_device_extensions)
{
	std::vector<const char*> ext_to_enable =
	{
		"VK_KHR_maintenance1",
		"VK_KHR_swapchain",
		"VK_KHR_dynamic_rendering"
	};

	for (const char* ext : ext_to_enable)
	{
		if (supported_device_extensions.contains(ext))
		{
			enabled_device_extensions.push_back(ext);
		}
	}
}
int VulkanContext::getQueueFamilyIndex(VkQueueFlagBits queue_family, std::span<VkQueueFamilyProperties> queue_family_properties)
{
	for (int queue_index = 0; queue_index < queue_family_properties.size(); queue_index++)
	{
		VkQueueFlags queue_flags = queue_family_properties[queue_index].queueFlags;

		if (!!(queue_family & VK_QUEUE_COMPUTE_BIT))
		{
			if (!!(queue_flags & VK_QUEUE_COMPUTE_BIT) && (queue_flags & VK_QUEUE_GRAPHICS_BIT) == 0)
			{
				return queue_index;
			}
		}
		else if (!!(queue_family & VK_QUEUE_TRANSFER_BIT))
		{
			if (!!(queue_flags & VK_QUEUE_TRANSFER_BIT) && (queue_flags & VK_QUEUE_GRAPHICS_BIT) == 0 && (queue_flags & VK_QUEUE_COMPUTE_BIT) == 0)
			{
				return queue_index;
			}
		}
		else
		{
			if (!!(queue_flags & queue_family))
			{
				return queue_index;
			}
		}
	}

	return -1;
}

#endif // ENGINE_PLATFORM_VULKAN