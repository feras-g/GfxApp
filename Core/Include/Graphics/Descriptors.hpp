#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_DESCRIPTORS_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_DESCRIPTORS_HPP

#include <Graphics/GraphicsEnums.hpp>
#include <Graphics/ResourceManager/ResourceHandle.hpp>
#include <Graphics/Sampler.hpp>

enum class DescriptorType : uint8_t
{
	NONE = 0,
	SAMPLER = 1,
	COMBINED_IMAGE_SAMPLER = 2,
	SAMPLED_IMAGE = 3,
	STORAGE_IMAGE = 4,
	UNIFORM_TEXEL_BUFFER = 5,
	STORAGE_TEXEL_BUFFER = 6,
	UNIFORM_BUFFER = 7,
	STORAGE_BUFFER = 8,
	UNIFORM_BUFFER_DYNAMIC = 9,
	STORAGE_BUFFER_DYNAMIC = 10,
	INPUT_ATTACHMENT = 11,
	COUNT
};

struct ImageDescriptor
{
	ResourceHandle imageHandle;
	ImageLayout imageLayout = ImageLayout::UNDEFINED;
	int mipLevel = -1; /* If mipLevel is -1, the image descriptor uses the image view to the whole image, otherwise, it uses the image view corresponding to the mip level */
	Sampler sampler;
};

struct BufferDescriptor
{
	ResourceHandle bufferHandle;
	uint64_t offset = 0;
	uint64_t range = 0;
};

/*
 * https://registry.khronos.org/VulkanSC/specs/1.0-extensions/man/html/VkDescriptorSetLayoutBinding.html
 * An entry in a descriptor set layout corresponding to zero or more descriptors of a descriptor type in a set.
 */
struct DescriptorBinding
{
	const char* debugName;
	uint32_t bindingNumber = 0; // Number associated to this descriptor binding inside the descriptor set layout
	uint32_t descriptorCount = 0; // Number of descriptors contained in this binding (accessed as an array if count is greater than 1)
	DescriptorType descriptorType = DescriptorType::NONE;
	ShaderStage shaderStages; // Shader stages that can access this binding
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_DESCRIPTORS_HPP
