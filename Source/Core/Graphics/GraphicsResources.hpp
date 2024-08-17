#pragma once

#include <Core/GeometryTypes.h>
#include <Core/Graphics/Components/ResourceHandle.h>
#include <Core/Graphics/GraphicsEnums.hpp>
#include <Core/Graphics/GraphicsPipelineStates.hpp>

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

struct GraphicsApiResource
{
	const char* debugName = nullptr;
	ResourceHandle gfxApiResourceHandle;
	virtual ~GraphicsApiResource() = default;
};

struct SwapchainDesc
{
	uint32_t width = 1;
	uint32_t height = 1;
	uint32_t imageCount = 2;
	Format format = Format::R8G8B8A8_UNORM;
	ColorSpace colorSpace = ColorSpace::SRGB_NON_LINEAR;
};

struct Swapchain
{
	SwapchainDesc desc;
	void* gfxApiObjectPtr = nullptr;
};

struct CommandBuffer
{
	void* gfxApiObjectPtr = nullptr;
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

	enum class Type
	{
		TEXTURE_1D,
		TEXTURE_2D,
		TEXTURE_3D,
	} imageType = Type::TEXTURE_2D;

	/* Based on https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageUsageFlags.html */
	enum Usage
	{
		COLOR_ATTACHMENT = 1 << 0,
		DEPTH_STENCIL_ATTACHMENT = 1 << 1,
		SAMPLED = 1 << 2, // Supports SAMPLING operation
		STORAGE = 1 << 3, // Supports LOAD, STORE, ATOMIC operations
		TRANSFER_DST = 1 << 4, 
	} imageUsage;
};

struct Texture : GraphicsApiResource
{
	TextureDesc desc;
};

struct RenderPassAttachment
{
	Texture texture;

	enum class Type
	{
		COLOR_ATTACHMENT,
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

	constexpr Format getFormat() { return texture.desc.format; }

	Type type;
	LoadOp loadOp;
	StoreOp storeOp;
	ImageLayout layoutBeforeRenderPass;
	ImageLayout layoutAfterRenderPass;
};

struct RenderPassColorAttachment : RenderPassAttachment
{
	Type type = Type::COLOR_ATTACHMENT;
	LoadOp loadOp = LoadOp::CLEAR;
	StoreOp storeOp = StoreOp::STORE;
	ImageLayout layoutBeforeRenderPass = ImageLayout::COLOR_ATTACHMENT;
	ImageLayout layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
	float clearValue[4] { 1.0f, 1.0f, 1.0f, 1.0f };
};

struct RenderPassDepthStencilAttachment : RenderPassAttachment
{
	Type type = Type::DEPTH_STENCIL_ATTACHMENT;
	LoadOp loadOp = LoadOp::CLEAR;
	StoreOp storeOp = StoreOp::STORE;
	ImageLayout layoutBeforeRenderPass = ImageLayout::DEPTH_STENCIL_ATTACHMENT;
	ImageLayout layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
	float depthClearValue = 1.0f;
	uint32_t stencilClearValue = 1;
};

struct RenderPassDesc
{
	std::vector<Format> colorFormats;
	Format* depthStencilFormat;
};

struct ShaderDesc
{
	ShaderStage stage;
};

struct Shader : GraphicsApiResource
{
	ShaderDesc desc;
};

struct GraphicsPipelineStateDesc
{
	const Shader* VS = nullptr;
	const Shader* FS = nullptr;

	// TODO: Vertex Input state
	VertexInputStateDesc vertexInputState;
	PrimitiveTopology primitiveTopology = PrimitiveTopology::TRIANGLE_LIST;	// D3D12 doesn't have Input Assembly State
	// TODO: Tessellation state
	RasterizationStateDesc rasterizationState;
	// TODO: Multisample state
	MultisampleStateDesc multisampleState;
	DepthStencilStateDesc depthStencilState;
	// TODO: Color blend state
	ColorBlendStateDesc colorBlendState;
	// TODO: Dynamic state
};

struct GraphicsPipeline : GraphicsApiResource
{
	GraphicsPipelineStateDesc desc;
};

struct BufferDesc
{
	uint32_t size = 0; /* size in bytes of the buffer to be created */

	/* Based on https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkBufferUsageFlagBits.html */
	enum Usage
	{
		INVALID = 0,
		TRANSFER_SRC = 0x00000001,
		TRANSFER_DST = 0x00000002,
		UNIFORM_TEXEL_BUFFER = 0x00000004,
		STORAGE_TEXEL_BUFFER = 0x00000008,
		UNIFORM_BUFFER = 0x00000010,
		STORAGE_BUFFER = 0x00000020,
		INDEX_BUFFER = 0x00000040,
		VERTEX_BUFFER = 0x00000080,
		INDIRECT_BUFFER = 0x00000100,
	} usage = INVALID;
};

struct Buffer : GraphicsApiResource
{
	BufferDesc desc;
};