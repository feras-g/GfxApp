#ifdef ENGINE_CONFIG_VULKAN

#include "VulkanDevice.h"

#include <span>
#include <string>
#include <unordered_set>
#include <vector>

static constexpr uint32_t VK_API_VERSION = VK_MAKE_VERSION(1, 3, 1);

static void setInstanceExtensionsAndLayers(std::vector<const char*>& enabledInstanceLayers, std::vector<const char*>& enabledInstanceExtensions);
static void setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supportedPhysicalDeviceExtensions, std::vector<const char*>& enabledPhysicalDeviceExtensions);
static int  get_queue_family_index(VkQueueFlagBits queueFamily, std::span<VkQueueFamilyProperties> queueFamilyProperties);

namespace vk
{
	VkResult Device::init()
	{
		// Instance
		VkApplicationInfo applicationInfo =
		{
			.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
			.pNext = NULL,
			.pApplicationName = "",
			.applicationVersion = 0,
			.pEngineName = "",
			.engineVersion = 0,
			.apiVersion = VK_API_VERSION,
		};

		std::vector<const char*> instanceLayers;
		std::vector<const char*> instanceExtensions;
		setInstanceExtensionsAndLayers(instanceLayers, instanceExtensions);

		std::unordered_set<std::string> supportedPhysicalDeviceExtensions;

		VkInstanceCreateInfo instanceCreateInfo =
		{
			.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
			.pApplicationInfo = &applicationInfo,
			.enabledLayerCount = (uint32_t)instanceLayers.size(),
			.ppEnabledLayerNames = instanceLayers.data(),
			.enabledExtensionCount = (uint32_t)instanceExtensions.size(),
			.ppEnabledExtensionNames = instanceExtensions.data(),
		};

		VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &instance);

		// Device
		if (result == VK_SUCCESS)
		{
			// Physical Device
			uint32_t physicalDeviceCount = 1;
			result = vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, &physicalDevice);

			if (result == VK_SUCCESS || result == VK_INCOMPLETE)
			{
				/* Physical Device properties */
				vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
				limits = physicalDeviceProperties.limits;

				/* Physical Device extension names */
				uint32_t supportedExtensionsCount = 0;
				vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &supportedExtensionsCount, nullptr);
				std::vector<VkExtensionProperties> supportedExtensionsProperties(supportedExtensionsCount);

				if (vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &supportedExtensionsCount, &supportedExtensionsProperties.front()) == VK_SUCCESS)
				{
					for (VkExtensionProperties& extProp : supportedExtensionsProperties)
					{
						supportedPhysicalDeviceExtensions.insert(extProp.extensionName);
					}
				}

				std::vector<const char*> deviceExtensions;
				setPhysicalDeviceExtensions(supportedPhysicalDeviceExtensions, deviceExtensions);

				/* Physical Device features */
				{
					physicalDeviceFeatures = {};
					physicalDeviceFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
					vkGetPhysicalDeviceFeatures2(physicalDevice, &physicalDeviceFeatures);

					VkPhysicalDeviceDescriptorIndexingFeaturesEXT descriptorIndexingFeature = {};
					VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeature = {};
					VkPhysicalDeviceMultiviewFeaturesKHR multiviewFeature = {};
					VkPhysicalDeviceDepthClampZeroOneFeaturesEXT depthClampFeature = {};
					VkPhysicalDeviceSynchronization2Features sync2Feature = {};
					VkPhysicalDeviceExtendedDynamicState3FeaturesEXT dynamicState3Feature = {};

					/* Descriptor indexing */
					descriptorIndexingFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT;
					descriptorIndexingFeature.pNext = &dynamicRenderingFeature;
					descriptorIndexingFeature.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
					descriptorIndexingFeature.descriptorBindingPartiallyBound = VK_TRUE;
					descriptorIndexingFeature.runtimeDescriptorArray = VK_TRUE;
					descriptorIndexingFeature.descriptorBindingVariableDescriptorCount = VK_TRUE;

					/* Dynamic rendering */
					dynamicRenderingFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
					dynamicRenderingFeature.pNext = &multiviewFeature;
					dynamicRenderingFeature.dynamicRendering = VK_TRUE;

					/* Multiview */
					multiviewFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES_KHR;
					multiviewFeature.pNext = &sync2Feature;
					multiviewFeature.multiview = VK_TRUE;

					/* Synchronization 2 */
					sync2Feature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES;
					sync2Feature.pNext = VK_NULL_HANDLE;
					sync2Feature.synchronization2 = VK_TRUE;

					/* Depth clamp */
					if (physicalDeviceFeatures.features.depthClamp == VK_TRUE)
					{
						depthClampFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_EXT;
						depthClampFeature.pNext = VK_NULL_HANDLE;
						depthClampFeature.depthClampZeroOne = VK_TRUE;
						sync2Feature.pNext = &depthClampFeature;
					}

					physicalDeviceFeatures.pNext = &descriptorIndexingFeature;
				}

				uint32_t queueFamilyCount = 0;
				std::vector<VkQueueFamilyProperties> queueFamilyProperties;
				vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
				queueFamilyProperties.resize(queueFamilyCount);
				vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilyProperties.data());

				queueFamilyIndices[QueueFamily::graphics] = get_queue_family_index(VK_QUEUE_GRAPHICS_BIT, queueFamilyProperties);
				queueFamilyIndices[QueueFamily::compute] = get_queue_family_index(VK_QUEUE_COMPUTE_BIT, queueFamilyProperties);
				queueFamilyIndices[QueueFamily::transfer] = get_queue_family_index(VK_QUEUE_TRANSFER_BIT, queueFamilyProperties);

				VkDeviceQueueCreateInfo queueCreateInfo[QueueFamily::count] = {};
				for (int i = 0; i < QueueFamily::count; i++)
				{
					queueCreateInfo[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
					queueCreateInfo[i].pQueuePriorities = &defaultQueuePriority;
					queueCreateInfo[i].queueCount = 1u;
					queueCreateInfo[i].queueFamilyIndex = queueFamilyIndices[i];
				}

				VkDeviceCreateInfo deviceCreateInfo =
				{
					.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
					.pNext = &physicalDeviceFeatures,
					.flags = 0,
					.queueCreateInfoCount = QueueFamily::count,
					.pQueueCreateInfos = queueCreateInfo,
					.enabledExtensionCount = (uint32_t)deviceExtensions.size(),
					.ppEnabledExtensionNames = deviceExtensions.data(),
					.pEnabledFeatures = nullptr,
				};

				result = vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &m_device);

				if (result == VK_SUCCESS)
				{
					vkGetDeviceQueue(m_device, queueFamilyIndices[QueueFamily::graphics], 0, &graphicsQueue);
					vkGetDeviceQueue(m_device, queueFamilyIndices[QueueFamily::compute], 0, &computeQueue);
					vkGetDeviceQueue(m_device, queueFamilyIndices[QueueFamily::transfer], 0, &transferQueue);
				}

				loadFunctionPointers(m_device);
			}
		}

		return result;
	}

	Device::~Device()
	{
		if (m_device)
		{
			vkDestroyDevice(m_device, nullptr);
		}
	}

	uint32_t Device::findMemoryType(uint32_t memory_type_bits, VkMemoryPropertyFlags memory_properties) const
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

	void Device::loadFunctionPointers(VkDevice Device)
	{
		fpCmdBeginDebugUtilsLabelEXT = PFN_vkCmdBeginDebugUtilsLabelEXT(vkGetDeviceProcAddr(Device, "vkCmdBeginDebugUtilsLabelEXT"));
		fpCmdEndDebugUtilsLabelEXT = PFN_vkCmdEndDebugUtilsLabelEXT(vkGetDeviceProcAddr(Device, "vkCmdEndDebugUtilsLabelEXT"));
		fpCmdInsertDebugUtilsLabelEXT = PFN_vkCmdInsertDebugUtilsLabelEXT(vkGetDeviceProcAddr(Device, "vkCmdInsertDebugUtilsLabelEXT"));
		fpSetDebugUtilsObjectNameEXT = PFN_vkSetDebugUtilsObjectNameEXT(vkGetDeviceProcAddr(Device, "vkSetDebugUtilsObjectNameEXT"));
	}
}

void setInstanceExtensionsAndLayers(std::vector<const char*>& enabled_instance_layers, std::vector<const char*>& enabled_instance_extensions)
{
	enabled_instance_extensions =
	{
		"VK_KHR_surface",
		"VK_EXT_debug_utils",
#ifdef _WIN32
		"VK_KHR_win32_surface",
#endif // _WIN32
#ifdef ENGINE_DEBUG /* ENGINE_DEBUG */
		"VK_EXT_validation_features",
#endif // ENGINE_DEBUG
	};

	enabled_instance_layers =
	{
#ifdef ENGINE_DEBUG
		"VK_LAYER_KHRONOS_validation",
#endif // ENGINE_DEBUG
		"VK_LAYER_LUNARG_monitor"
	};
}
void setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supported_device_extensions, std::vector<const char*>& enabled_device_extensions)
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

int get_queue_family_index(VkQueueFlagBits queue_family, std::span<VkQueueFamilyProperties> queue_family_properties)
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

#endif // ENGINE_CONFIG_VULKAN