#ifdef ENGINE_PLATFORM_VULKAN

#include "VulkanContext.h"
#include <Core/Util/Logger.h>

uint32_t VulkanContext::findMemoryType(uint32_t memoryTypeBits, VkMemoryPropertyFlags memoryProperties) const
{
	VkPhysicalDeviceMemoryProperties memProperties;
	vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
	{
		if ((memoryTypeBits & (1 << i) && (memProperties.memoryTypes[i].propertyFlags & memoryProperties) == memoryProperties))
		{
			return i;
		}
	}

	return 0;
}

void VulkanContext::loadFunctionPointers()
{
#ifdef ENGINE_DEBUG_BUILD
	fpCmdBeginDebugUtilsLabelEXT = PFN_vkCmdBeginDebugUtilsLabelEXT(vkGetDeviceProcAddr(device, "vkCmdBeginDebugUtilsLabelEXT"));
	fpCmdEndDebugUtilsLabelEXT = PFN_vkCmdEndDebugUtilsLabelEXT(vkGetDeviceProcAddr(device, "vkCmdEndDebugUtilsLabelEXT"));
	fpCmdInsertDebugUtilsLabelEXT = PFN_vkCmdInsertDebugUtilsLabelEXT(vkGetDeviceProcAddr(device, "vkCmdInsertDebugUtilsLabelEXT"));
	fpSetDebugUtilsObjectNameEXT = PFN_vkSetDebugUtilsObjectNameEXT(vkGetDeviceProcAddr(device, "vkSetDebugUtilsObjectNameEXT"));
	fpSetDebugUtilsObjectNameEXT = PFN_vkSetDebugUtilsObjectNameEXT(vkGetDeviceProcAddr(device, "vkSetDebugUtilsObjectNameEXT"));
	fpCreateDebugUtilsMessengerEXT = PFN_vkCreateDebugUtilsMessengerEXT(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
	fpDestroyDebugUtilsMessengerEXT = PFN_vkDestroyDebugUtilsMessengerEXT(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
#endif // ENGINE_DEBUG_BUILD

	fpCmdSetPolygonModeEXT = PFN_vkCmdSetPolygonModeEXT(vkGetDeviceProcAddr(device, "vkCmdSetPolygonModeEXT"));
}
bool VulkanContext::setInstanceExtensionsAndLayers(std::vector<const char*>& enabledInstanceLayers, std::vector<const char*>& enabledInstanceExtensions)
{
	// Instance extensions
	const std::vector<const char*> requestedInstanceLayers
	{
#ifdef ENGINE_DEBUG_BUILD
		"VK_LAYER_KHRONOS_validation",
#endif // ENGINE_DEBUG_BUILD
		"VK_LAYER_LUNARG_monitor",
	};

	uint32_t layerPropertiesCount = 0;
	VkResult result = vkEnumerateInstanceLayerProperties(&layerPropertiesCount, nullptr);

	if (result == VK_SUCCESS || result == VK_INCOMPLETE)
	{
		std::vector<VkLayerProperties> layerProperties(layerPropertiesCount);
		vkEnumerateInstanceLayerProperties(&layerPropertiesCount, layerProperties.data());

		for (int i = 0; i < requestedInstanceLayers.size(); i++)
		{
			bool found = false;
			for (const VkLayerProperties& layerProperty : layerProperties)
			{
				if (strcmp(layerProperty.layerName, requestedInstanceLayers[i]) == 0)
				{
					found = true;
					enabledInstanceLayers.push_back(requestedInstanceLayers[i]);
					break;
				}
			}

			if (not found)
			{
				LOG_WARN("{} instance layer is not available", requestedInstanceLayers[i]);
			}
		}
	}
	else
	{
		LOG_ERROR("vkEnumerateInstanceLayerProperties failed.");
		return false;
	}

	// Instance layers
	const std::vector<const char*> requestedInstanceExtensions
	{
		VK_KHR_SURFACE_EXTENSION_NAME,
#ifdef _WIN32
		VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
#endif // _WIN32
#ifdef ENGINE_DEBUG_BUILD /* ENGINE_DEBUG_BUILD */
		VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
#endif // ENGINE_DEBUG_BUILD
	};

	uint32_t extensionPropertiesCount = 0;
	result = vkEnumerateInstanceExtensionProperties(nullptr, &extensionPropertiesCount, nullptr);
	if (result == VK_SUCCESS || result == VK_INCOMPLETE)
	{
		std::vector<VkExtensionProperties> extensionProperties(extensionPropertiesCount);
		result = vkEnumerateInstanceExtensionProperties(nullptr, &extensionPropertiesCount, extensionProperties.data());

		for (int i = 0; i < requestedInstanceExtensions.size(); i++)
		{
			bool found = false;
			for (const VkExtensionProperties& extensionProperty : extensionProperties)
			{
				if (strcmp(extensionProperty.extensionName, requestedInstanceExtensions[i]) == 0)
				{
					found = true;
					enabledInstanceExtensions.push_back(requestedInstanceExtensions[i]);
					break;
				}
			}

			if (not found)
			{
				LOG_WARN("{} instance extension is not available", requestedInstanceExtensions[i]);
			}
		}
	}
	else
	{
		LOG_ERROR("vkEnumerateInstanceExtensionProperties error.");
		return false;
	}

	return true;
}
void VulkanContext::setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supportedDeviceExtensions, std::vector<const char*>& enabledDeviceExtensions)
{
	std::vector<const char*> requestedDeviceExtensions =
	{
		VK_KHR_MAINTENANCE1_EXTENSION_NAME,
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME,
		VK_EXT_DEPTH_CLAMP_ZERO_ONE_EXTENSION_NAME,
		VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME
	};

	for (const char* ext : requestedDeviceExtensions)
	{
		if (supportedDeviceExtensions.contains(ext))
		{
			enabledDeviceExtensions.push_back(ext);
		}
	}
}

int VulkanContext::getQueueFamilyIndex(VkQueueFlagBits queueFamily, std::span<VkQueueFamilyProperties> queueFamilyProperties) const
{
	for (int queue_index = 0; queue_index < queueFamilyProperties.size(); queue_index++)
	{
		VkQueueFlags queue_flags = queueFamilyProperties[queue_index].queueFlags;
		
		if ((queueFamily & VK_QUEUE_COMPUTE_BIT) == VK_QUEUE_COMPUTE_BIT)
		{
			if (((queue_flags & VK_QUEUE_COMPUTE_BIT) == VK_QUEUE_COMPUTE_BIT) && ((queue_flags & VK_QUEUE_GRAPHICS_BIT) == 0))
			{
				return queue_index;
			}
		}
		else if ((queueFamily & VK_QUEUE_TRANSFER_BIT) == VK_QUEUE_TRANSFER_BIT)
		{
			if (((queue_flags & VK_QUEUE_TRANSFER_BIT) == VK_QUEUE_TRANSFER_BIT) && (queue_flags & VK_QUEUE_GRAPHICS_BIT) == 0 && (queue_flags & VK_QUEUE_COMPUTE_BIT) == 0)
			{
				return queue_index;
			}
		}
		else if ((queue_flags & queueFamily) == queueFamily)
		{
			return queue_index;
		}
	}

	return -1;
}

#endif // ENGINE_PLATFORM_VULKAN