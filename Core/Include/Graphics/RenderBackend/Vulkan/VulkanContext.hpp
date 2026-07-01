#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCONTEXT_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCONTEXT_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.hpp"

#include "Graphics/RenderBackend/RenderBackendContext.hpp"
#include "Graphics/GraphicsEnums.hpp"

#include <typeindex>
#include <array>
#include <vector>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <string>

/*
* Holds the common objects related to a Vulkan context
* i.e device, physical device, instance and queue objects
*/

class VulkanContext : public RenderBackendContext
{
public:
	static constexpr uint32_t VK_API_VERSION = VK_MAKE_VERSION(1, 3, 1);

	VkDevice device = VK_NULL_HANDLE;
	VkInstance instance = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	VkPhysicalDeviceLimits limits = {};
	VkPhysicalDeviceProperties physicalDeviceProperties = {};
	VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties = {};
	VkPhysicalDeviceFeatures2 physicalDeviceFeatures = {};

	/* Queue */
	float defaultQueuePriority = 1.0;
	std::array<uint32_t, QueueFamily::QF_COUNT> queueFamilyIndices;

	/* Queues indexed by queue family */
	std::array<VkQueue, QueueFamily::QF_COUNT> queue;

	/* Function pointers */
	PFN_vkCmdBeginDebugUtilsLabelEXT	 fpCmdBeginDebugUtilsLabelEXT = VK_NULL_HANDLE;
	PFN_vkCmdEndDebugUtilsLabelEXT		 fpCmdEndDebugUtilsLabelEXT = VK_NULL_HANDLE;
	PFN_vkCmdInsertDebugUtilsLabelEXT	 fpCmdInsertDebugUtilsLabelEXT = VK_NULL_HANDLE;
	PFN_vkCreateDebugUtilsMessengerEXT   fpCreateDebugUtilsMessengerEXT = VK_NULL_HANDLE;
	PFN_vkDestroyDebugUtilsMessengerEXT  fpDestroyDebugUtilsMessengerEXT = VK_NULL_HANDLE;
	PFN_vkCmdSetPolygonModeEXT			 fpCmdSetPolygonModeEXT = VK_NULL_HANDLE;

#ifdef ENGINE_DEBUG_BUILD
	VkDebugUtilsMessengerEXT debugUtilsMessenger = VK_NULL_HANDLE;
#endif // ENGINE_DEBUG_BUILD

	// Still visible in release build, but is a no-op
	template<typename T>
	void SetDebugName(T object, const char* name);

	/* Utils */
	uint32_t findMemoryType(uint32_t memory_type_bits, VkMemoryPropertyFlags memory_properties) const;
	int  getQueueFamilyIndex(VkQueueFlagBits queueFamily, std::span<VkQueueFamilyProperties> queueFamilyProperties) const;
	void loadFunctionPointers();
	bool setInstanceExtensionsAndLayers(std::vector<const char*>& enabledInstanceLayers, std::vector<const char*>& enabledInstanceExtensions);
	void setPhysicalDeviceExtensions(const std::unordered_set<std::string>& supportedPhysicalDeviceExtensions, std::vector<const char*>& enabledPhysicalDeviceExtensions);

private:
	PFN_vkSetDebugUtilsObjectNameEXT	 fpSetDebugUtilsObjectNameEXT = VK_NULL_HANDLE;
};

#ifdef ENGINE_DEBUG_BUILD

static std::unordered_map <std::type_index, VkObjectType> s_mapVkObjectToObjectType =
{
   { std::type_index(typeid(VkInstance)),	VK_OBJECT_TYPE_INSTANCE },
   { std::type_index(typeid(VkPhysicalDevice)),	VK_OBJECT_TYPE_PHYSICAL_DEVICE },
   { std::type_index(typeid(VkDevice)),	VK_OBJECT_TYPE_DEVICE },
   { std::type_index(typeid(VkQueue)),	VK_OBJECT_TYPE_QUEUE },
   { std::type_index(typeid(VkSemaphore)),	VK_OBJECT_TYPE_SEMAPHORE },
   { std::type_index(typeid(VkCommandBuffer)),	VK_OBJECT_TYPE_COMMAND_BUFFER },
   { std::type_index(typeid(VkFence)),	VK_OBJECT_TYPE_FENCE },
   { std::type_index(typeid(VkDeviceMemory)),	VK_OBJECT_TYPE_DEVICE_MEMORY },
   { std::type_index(typeid(VkBuffer)),	VK_OBJECT_TYPE_BUFFER },
   { std::type_index(typeid(VkImage)),	VK_OBJECT_TYPE_IMAGE },
   { std::type_index(typeid(VkEvent)),	VK_OBJECT_TYPE_EVENT },
   { std::type_index(typeid(VkQueryPool)),	VK_OBJECT_TYPE_QUERY_POOL },
   { std::type_index(typeid(VkBufferView)),	VK_OBJECT_TYPE_BUFFER_VIEW },
   { std::type_index(typeid(VkImageView)),	VK_OBJECT_TYPE_IMAGE_VIEW },
   { std::type_index(typeid(VkShaderModule)),	VK_OBJECT_TYPE_SHADER_MODULE },
   { std::type_index(typeid(VkPipelineCache)),	VK_OBJECT_TYPE_PIPELINE_CACHE },
   { std::type_index(typeid(VkPipelineLayout)),	VK_OBJECT_TYPE_PIPELINE_LAYOUT },
   { std::type_index(typeid(VkRenderPass)),	VK_OBJECT_TYPE_RENDER_PASS },
   { std::type_index(typeid(VkPipeline)),	VK_OBJECT_TYPE_PIPELINE },
   { std::type_index(typeid(VkDescriptorSetLayout)),	VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT },
   { std::type_index(typeid(VkSampler)),	VK_OBJECT_TYPE_SAMPLER },
   { std::type_index(typeid(VkDescriptorPool)),	VK_OBJECT_TYPE_DESCRIPTOR_POOL },
   { std::type_index(typeid(VkDescriptorSet)),	VK_OBJECT_TYPE_DESCRIPTOR_SET },
   { std::type_index(typeid(VkFramebuffer)),	VK_OBJECT_TYPE_FRAMEBUFFER },
   { std::type_index(typeid(VkCommandPool)),	VK_OBJECT_TYPE_COMMAND_POOL },
   { std::type_index(typeid(VkSamplerYcbcrConversion)),	VK_OBJECT_TYPE_SAMPLER_YCBCR_CONVERSION },
   { std::type_index(typeid(VkDescriptorUpdateTemplate)),	VK_OBJECT_TYPE_DESCRIPTOR_UPDATE_TEMPLATE },
   { std::type_index(typeid(VkPrivateDataSlot)),	VK_OBJECT_TYPE_PRIVATE_DATA_SLOT },
   { std::type_index(typeid(VkSurfaceKHR)),	VK_OBJECT_TYPE_SURFACE_KHR },
   { std::type_index(typeid(VkSwapchainKHR)),	VK_OBJECT_TYPE_SWAPCHAIN_KHR },
   { std::type_index(typeid(VkDisplayKHR)),	VK_OBJECT_TYPE_DISPLAY_KHR },
   { std::type_index(typeid(VkDisplayModeKHR)),	VK_OBJECT_TYPE_DISPLAY_MODE_KHR },
   { std::type_index(typeid(VkDebugReportCallbackEXT)),	VK_OBJECT_TYPE_DEBUG_REPORT_CALLBACK_EXT },
   { std::type_index(typeid(VkVideoSessionKHR)),	VK_OBJECT_TYPE_VIDEO_SESSION_KHR },
   { std::type_index(typeid(VkVideoSessionParametersKHR)),	VK_OBJECT_TYPE_VIDEO_SESSION_PARAMETERS_KHR },
   { std::type_index(typeid(VkCuModuleNVX)),	VK_OBJECT_TYPE_CU_MODULE_NVX },
   { std::type_index(typeid(VkCuFunctionNVX)),	VK_OBJECT_TYPE_CU_FUNCTION_NVX },
   { std::type_index(typeid(VkDebugUtilsMessengerEXT)),	VK_OBJECT_TYPE_DEBUG_UTILS_MESSENGER_EXT },
   { std::type_index(typeid(VkAccelerationStructureKHR)),	VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR },
   { std::type_index(typeid(VkValidationCacheEXT)),	VK_OBJECT_TYPE_VALIDATION_CACHE_EXT },
   { std::type_index(typeid(VkAccelerationStructureNV)),	VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_NV },
   { std::type_index(typeid(VkPerformanceConfigurationINTEL)),	VK_OBJECT_TYPE_PERFORMANCE_CONFIGURATION_INTEL },
   { std::type_index(typeid(VkDeferredOperationKHR)),	VK_OBJECT_TYPE_DEFERRED_OPERATION_KHR },
   { std::type_index(typeid(VkIndirectCommandsLayoutNV)),	VK_OBJECT_TYPE_INDIRECT_COMMANDS_LAYOUT_NV },
   { std::type_index(typeid(VkCudaModuleNV)),	VK_OBJECT_TYPE_CUDA_MODULE_NV },
   { std::type_index(typeid(VkCudaFunctionNV)),	VK_OBJECT_TYPE_CUDA_FUNCTION_NV },
   //{ std::type_index(typeid(VkBufferCollectionFUCHSIA)),	VK_OBJECT_TYPE_BUFFER_COLLECTION_FUCHSIA },
   { std::type_index(typeid(VkMicromapEXT)),	VK_OBJECT_TYPE_MICROMAP_EXT },
   { std::type_index(typeid(VkOpticalFlowSessionNV)),	VK_OBJECT_TYPE_OPTICAL_FLOW_SESSION_NV },
   { std::type_index(typeid(VkShaderEXT)),	VK_OBJECT_TYPE_SHADER_EXT },
   { std::type_index(typeid(VkDescriptorUpdateTemplateKHR)),	VK_OBJECT_TYPE_DESCRIPTOR_UPDATE_TEMPLATE_KHR },
   { std::type_index(typeid(VkSamplerYcbcrConversionKHR)),	VK_OBJECT_TYPE_SAMPLER_YCBCR_CONVERSION_KHR },
   //{ std::type_index(typeid(VkPrivateDataSlotKHR)),	VK_OBJECT_TYPE_PRIVATE_DATA_SLOT_EXT },
};


template<typename T>
void VulkanContext::SetDebugName(T object, const char* name)
{
	VkDebugUtilsObjectNameInfoEXT debugUtilsObjectName =
	{
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
		.objectType = s_mapVkObjectToObjectType.at(std::type_index(typeid(object))),
		.objectHandle = (uint64_t)object,
		.pObjectName = name,
	};

	fpSetDebugUtilsObjectNameEXT(device, &debugUtilsObjectName);
}

#else

template<typename T>
void VulkanContext::SetDebugName(T object, const char* name)
{

}

#endif // ENGINE_DEBUG_BUILD

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCONTEXT_HPP
