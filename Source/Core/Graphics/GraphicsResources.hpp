#pragma once

#include <Core/GeometryTypes.h>
#include <Core/Graphics/ResourceManager/ResourceHandle.h>
#include <Core/Graphics/GraphicsEnums.hpp>
#include <Core/Graphics/GraphicsPipelineStates.hpp>
#include <Core/Util/Assert.hpp>

#include <memory>
#include <vector>

/* 
	Contains cross-API graphics resource description 
	Each resource definition follows the following schema

	struct ResourceDesc
	{
		// type1 propertyName1
		// type2 propertyName2
		// type3 propertyName3
		// type4 propertyName4
	};

	struct Resource : GraphicsApiResource
	{
		ResourceDesc desc;

		const char* debugName = nullptr;
		void* gfxApiObject = nullptr;
	};
*/

class GraphicsApiResource
{
public:
	friend class RenderBackend;
	friend class VulkanRenderBackend;

	const char* debugName = nullptr;
	bool IsValid() const { return gfxApiResourceHandle.IsValid() || !!(gfxApiObjectPtr); }

	void* GetGfxApiResourcePtr() const { return gfxApiObjectPtr; }
	ResourceHandle GetGfxApiResourceHandle() const { return gfxApiResourceHandle; }
	virtual ~GraphicsApiResource() = default;
private:
	void* gfxApiObjectPtr = nullptr;
	ResourceHandle gfxApiResourceHandle; // To be set only by render backends
};

struct CommandBuffer : GraphicsApiResource
{
};

/* Based on https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageUsageFlags.html */
enum ImageUsage
{
	USAGE_NONE = 0,
	USAGE_TRANSFER_SRC = 0x00000001,
	USAGE_TRANSFER_DST = 0x00000002,
	USAGE_SAMPLED = 0x00000004,
	USAGE_STORAGE = 0x00000008,
	USAGE_COLOR_ATTACHMENT = 0x00000010,
	USAGE_DEPTH_STENCIL_ATTACHMENT = 0x00000020,
};

enum class ImageType
{
	TEXTURE_1D,
	TEXTURE_2D,
	TEXTURE_3D,
};

/* https://learn.microsoft.com/en-us/windows/uwp/graphics-concepts/texture-filtering */
/* https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkSamplerMipmapMode.html */
enum class TexelFilter
{
	NEAREST = 0,
	LINEAR = 1,
};

/* https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_sampler_desc */
/* https://registry.khronos.org/vulkan/specs/latest/man/html/VkSamplerAddressMode.html */

enum class SamplerAddressMode
{
	REPEAT = 0,	// Aka Wrap for D3D12
	MIRRORED_REPEAT = 1,
	CLAMP_TO_EDGE = 2,
	CLAMP_TO_BORDER = 3,
};

struct SamplerDesc
{
	struct AddressMode // Wrap mode
	{
		/* Specifies the method to use for resolving a U, V, or W texture coordinate that is outside the 0 to 1 range */
		SamplerAddressMode U = SamplerAddressMode::REPEAT;
		SamplerAddressMode V = SamplerAddressMode::REPEAT;
		SamplerAddressMode W = SamplerAddressMode::REPEAT;
	} addressMode;

	struct MinMagMip
	{
		TexelFilter minFilter = TexelFilter::LINEAR;
		TexelFilter magFilter = TexelFilter::LINEAR;
		TexelFilter mipFilter = TexelFilter::LINEAR;
	} filtering;

	bool enableAnisotropy = true;
};

struct Sampler : GraphicsApiResource
{
	SamplerDesc desc;
};

struct TextureDesc
{
	uint32_t width = 1;
	uint32_t height = 1;
	uint32_t depth = 1;
	uint32_t arrayLayers = 1;
	uint32_t mipLevels = 1;
	uint32_t sampleCount = 1;
	Format   format = Format::NONE;
	ImageLayout imageLayout = ImageLayout::UNDEFINED;
	ImageAspect imageAspect = ImageAspect::ASPECT_NONE;
	ImageType imageType = ImageType::TEXTURE_2D;
	ImageUsage imageUsage = USAGE_NONE;
};

struct Texture : GraphicsApiResource
{
	TextureDesc desc;
	Sampler sampler; // optional
};


struct SwapchainDesc
{
	uint32_t width = 1;
	uint32_t height = 1;
	uint32_t imageCount = 2;
	Format format = Format::R8G8B8A8_SRGB;
	ColorSpace colorSpace = ColorSpace::SRGB_NON_LINEAR;
};

struct Swapchain : GraphicsApiResource
{
	SwapchainDesc desc;
	std::vector<Texture> textures; /* One for each color buffer */
	uint32_t currentImageIndex = 0; /* The currently acquired swapchain index set by the graphics API */
};

struct RenderPassAttachment
{
	Texture texture;

	enum class Type
	{
		COLOR_ATTACHMENT,
		DEPTH_ATTACHMENT,
		DEPTH_STENCIL_ATTACHMENT,
	};

	enum class LoadOp
	{
		LOAD,
		CLEAR,
		DONT_CARE
	};

	enum class StoreOp
	{
		STORE, 
		DONT_CARE
	};

	constexpr Format getFormat() const { return texture.desc.format; }

	Type type = Type::COLOR_ATTACHMENT;
	LoadOp loadOp = LoadOp::CLEAR;
	StoreOp storeOp = StoreOp::STORE;
	ImageLayout layoutBeforeRenderPass = ImageLayout::UNDEFINED;
	ImageLayout layoutAfterRenderPass = ImageLayout::UNDEFINED;

	float clearValue[4]{ 1.0f, 1.0f, 1.0f, 1.0f };
	float depthClearValue = 1.0f;
	uint32_t stencilClearValue = 1;
};

struct RenderPassColorAttachment : RenderPassAttachment
{
	RenderPassColorAttachment()
	{
		type = Type::COLOR_ATTACHMENT;
		loadOp = LoadOp::CLEAR;
		storeOp = StoreOp::STORE;
		layoutBeforeRenderPass = ImageLayout::COLOR_ATTACHMENT;
		layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
		clearValue[0] = 1.0f;
		clearValue[1] = 1.0f;
		clearValue[2] = 1.0f;
		clearValue[3] = 1.0f;
	}


};

struct RenderPassDepthStencilAttachment : RenderPassAttachment
{
	RenderPassDepthStencilAttachment()
	{
		type = Type::DEPTH_STENCIL_ATTACHMENT;
		loadOp = LoadOp::CLEAR;
		storeOp = StoreOp::STORE;
		layoutBeforeRenderPass = ImageLayout::DEPTH_STENCIL_ATTACHMENT;
		layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
		depthClearValue = 1.0f;
		stencilClearValue = 1;
	}
};

struct RenderPassDepthAttachment : RenderPassAttachment
{
	RenderPassDepthAttachment()
	{
		type = Type::DEPTH_ATTACHMENT;
		loadOp = LoadOp::CLEAR;
		storeOp = StoreOp::STORE;
		layoutBeforeRenderPass = ImageLayout::DEPTH_ATTACHMENT;
		layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
		depthClearValue = 1.0f;
	}
};

struct RenderPassDesc
{
	std::vector<Format> colorFormats;
	Format depthStencilFormat = Format::NONE;
};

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
	uint32_t offset = 0;
	uint32_t range = 0;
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

static constexpr const char* defaultShaderEntryPointName = "main";

struct DescriptorSetLayout : GraphicsApiResource
{
	std::vector<DescriptorBinding> bindings;
};

class DescriptorSet : public GraphicsApiResource
{
public:

	DescriptorSetLayout & GetLayout()
	{
		return m_Layout;
	}

	DescriptorSetLayout const & GetLayout() const
	{
		return m_Layout;
	}

	void AssignLayout(DescriptorSetLayout& newLayout)
	{
		bufferDescriptorData.clear();
		imageDescriptorData.clear();
		descriptorDataOffset.clear();
		m_Layout = newLayout;
		for (size_t i = 0; i < newLayout.bindings.size(); i++)
		{
			lastBindingNumber = std::max(lastBindingNumber, newLayout.bindings[i].bindingNumber);
			DescriptorBinding& binding = newLayout.bindings[i];

			if (binding.descriptorType == DescriptorType::STORAGE_BUFFER || binding.descriptorType == DescriptorType::UNIFORM_BUFFER)
			{
				descriptorDataOffset.push_back(bufferDescriptorData.size());

				for (uint32_t descriptorIdx = 0; descriptorIdx < binding.descriptorCount; descriptorIdx++)
				{
					bufferDescriptorData.emplace_back();
				}
			}
			else if (binding.descriptorType == DescriptorType::COMBINED_IMAGE_SAMPLER || binding.descriptorType == DescriptorType::SAMPLED_IMAGE || binding.descriptorType == DescriptorType::STORAGE_IMAGE)
			{
				descriptorDataOffset.push_back(imageDescriptorData.size());

				for (uint32_t descriptorIdx = 0; descriptorIdx < binding.descriptorCount; descriptorIdx++)
				{
					imageDescriptorData.emplace_back();
				}
			}
			else
			{
				ENGINE_ASSERT_NOT_IMPLEMENTED();
			}
		}
	}

	void AddBufferDescriptorBinding(DescriptorType type, ShaderStage stage, uint32_t count, const std::vector<BufferDescriptor>& bufferDescriptors)
	{
		m_Layout.bindings.push_back(
		{
			.debugName = "Buffer Descriptor Binding",
			.bindingNumber = lastBindingNumber++,
			.descriptorCount = count,
			.descriptorType = type,
			.shaderStages = stage,
		});

		descriptorDataOffset.push_back(bufferDescriptorData.size());

		for (const BufferDescriptor& bufferDescriptor : bufferDescriptors)
		{
			bufferDescriptorData.push_back(bufferDescriptor);
		}
		isUpdated = false;
	}

	void addImageDescriptorBinding(DescriptorType type, ShaderStage stage, uint32_t count, const std::vector<ImageDescriptor>& imageDescriptors)
	{
		m_Layout.bindings.push_back(
			{
				.debugName = "Image Descriptor Binding",
				.bindingNumber = lastBindingNumber++,
				.descriptorCount = count,
				.descriptorType = type,
				.shaderStages = stage
			});
		
		descriptorDataOffset.push_back(imageDescriptorData.size());

		for (const ImageDescriptor& imageDescriptor : imageDescriptors)
		{
			imageDescriptorData.push_back(imageDescriptor);
		}

		isUpdated = false;
	}

	void WriteDescriptorBindingData(size_t bindingNumber, std::vector<BufferDescriptor> updatedBufferDescriptor)
	{
		for (size_t i = 0; i < updatedBufferDescriptor.size(); i++)
		{
			bufferDescriptorData[descriptorDataOffset[bindingNumber] + i] = updatedBufferDescriptor[i];
		}
		isUpdated = false;
	}

	void WriteDescriptorBindingData(size_t bindingNumber, std::vector<ImageDescriptor> updatedImageDescriptor)
	{
		for (size_t i = 0; i < updatedImageDescriptor.size(); i++)
		{
			imageDescriptorData[descriptorDataOffset[bindingNumber] + i] = updatedImageDescriptor[i];
		}
		isUpdated = false;
	}

	/* 
	 *	bindingNumber The index of the binding in the descriptor set
	 *	descriptorOffset needed if the binding is a descriptor array
	 */
	ImageDescriptor const & getImageDescriptor(size_t bindingNumber, size_t descriptorOffset = 0) const
	{
		return imageDescriptorData[descriptorDataOffset[bindingNumber] + descriptorOffset];
	}

	BufferDescriptor const& getBufferDescriptor(size_t bindingNumber, size_t descriptorOffset = 0) const
	{
		return bufferDescriptorData[descriptorDataOffset[bindingNumber] + descriptorOffset];
	}

private:
	// Actual descriptor data associated to this binding
	std::vector<BufferDescriptor> bufferDescriptorData;
	std::vector<ImageDescriptor> imageDescriptorData;

	/* Stores for each descriptor binding index, the starting offset into the buffer/image descriptor array */
	std::vector<size_t> descriptorDataOffset;

	uint32_t lastBindingNumber = 0;

	/* If the caller has written descriptor data, they need to be updated */
	bool isUpdated = false;

	DescriptorSetLayout m_Layout;

	friend class VulkanRenderBackend;
};

struct DescriptorPoolSize
{
	DescriptorType descriptorType = DescriptorType::NONE;
	uint32_t descriptorCount = 0;
};

struct DescriptorPoolDesc
{
	std::vector<DescriptorPoolSize> descriptorCounts;
};

struct DescriptorPool : GraphicsApiResource
{
	DescriptorPoolDesc desc;
};

struct ShaderDesc
{
	ShaderStage stage;
	const char* shaderFilename;
};

struct Shader : GraphicsApiResource
{
	ShaderDesc desc;
};

struct VertexShader : Shader
{
	VertexShader() { desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX }; }
};

struct FragmentShader : Shader
{
	FragmentShader() { desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT }; }
};

struct ComputeShader : Shader
{
	ComputeShader() { desc = { .stage = ShaderStage::SHADER_STAGE_COMPUTE }; }
};

struct PushConstantRange
{
	uint32_t offset = 0;
	uint32_t size = 0;
	ShaderStage shaderStage;
};

struct GraphicsPipelineDesc
{
	ResourceHandle VS;
	ResourceHandle FS;

	VertexInputStateDesc vertexInputState;
	PrimitiveTopology primitiveTopology = PrimitiveTopology::TRIANGLE_LIST;	// D3D12 doesn't have Input Assembly State
	RasterizationStateDesc rasterizationState;
	MultisampleStateDesc multisampleState;
	DepthStencilStateDesc depthStencilState;
	ColorBlendStateDesc colorBlendState;

	std::vector<DescriptorSetLayout> descriptorSetLayouts;
	std::vector<PushConstantRange> pushConstantRanges;

	RenderPassDesc renderPassDesc;
};

struct GraphicsPipeline : GraphicsApiResource
{
	GraphicsPipelineDesc desc;
};

struct ComputePipelineDesc
{
	ResourceHandle CS;
	std::vector<DescriptorSetLayout> descriptorSetLayouts;
	std::vector<PushConstantRange> pushConstantRanges;
};

struct ComputePipeline : GraphicsApiResource
{
	ComputePipelineDesc desc;
};

enum MemoryType
{
	MEMORY_TYPE_DEVICE_LOCAL = 0x00000001,
	MEMORY_TYPE_HOST_VISIBLE = 0x00000002,
	MEMORY_TYPE_HOST_COHERENT = 0x00000004,
	MEMORY_TYPE_HOST_CACHED = 0x00000008,
	MEMORY_TYPE_LAZILY_ALLOCATED = 0x00000010,
	MEMORY_TYPE_PROTECTED = 0x00000020,
	MEMORY_TYPE_DEVICE_COHERENT = 0x00000040,
	MEMORY_TYPE_DEVICE_UNCACHED = 0x00000080,
};

/* Based on https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkBufferUsageFlagBits.html */
enum BufferUsage
{
	BU_INVALID = 0,
	BU_TRANSFER_SRC = 0x00000001,
	BU_TRANSFER_DST = 0x00000002,
	BU_UNIFORM_TEXEL_BUFFER = 0x00000004,
	BU_STORAGE_TEXEL_BUFFER = 0x00000008,
	BU_UNIFORM_BUFFER = 0x00000010,
	BU_STORAGE_BUFFER = 0x00000020,
	BU_INDEX_BUFFER = 0x00000040,
	BU_VERTEX_BUFFER = 0x00000080,
	BU_INDIRECT_BUFFER = 0x00000100,
};

struct BufferDesc
{
	/* Size in bytes of the buffer to be created */
	uint32_t sizeBytes = 0; 

	MemoryType memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;

	BufferUsage usageFlags = BU_INVALID;
};

struct Buffer : GraphicsApiResource
{
	BufferDesc desc;

	/* Host accessible pointer to GPU memory. Buffers are persistently mapped */
	bool isMapped = false;
	void* mapPtr = nullptr;
};