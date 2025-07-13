#pragma once

#include <cstdint>
#include <array>

/* Contains cross-API enums */

enum class Format : uint32_t
{
	NONE = 0,
	R8G8B8A8_UNORM = 1,
	D16_UNORM = 2,
	D16_UNORM_S8_UINT = 3,
	D24_UNORM_S8_UINT = 4,
	D32_SFLOAT_S8_UINT = 5,
	S8_UINT = 6,
	R8_UINT = 7,
	R16G16_SFLOAT = 8,
	R32G32_SFLOAT = 9,
	R16G16B16_SFLOAT = 10,
	R32G32B32_SFLOAT = 11,
	R32G32B32A32_SFLOAT = 12,
	D32_SFLOAT = 13,
	R32G32_UINT = 14,
	R16G16_UNORM = 15,
	R8_UNORM = 16,
	R8G8_UNORM = 17,
	R8G8B8A8_SRGB = 18,
	R16G16B16A16_UNORM = 19,
};

static constexpr uint32_t GetFormatSizeInBytes(Format format)
{
	switch (format)
	{
	case Format::R8G8B8A8_UNORM:
		return 4;
	case Format::D16_UNORM:
		return 2;
	case Format::D16_UNORM_S8_UINT:
		return 3;
	case Format::D24_UNORM_S8_UINT:
		return 4;
	case Format::D32_SFLOAT_S8_UINT:
		return 8;
	case Format::S8_UINT:
		return 1;
	case Format::R8_UINT:
		return 1;
	case Format::R16G16_SFLOAT:
		return 4;
	case Format::R32G32_SFLOAT:
		return 8;
	case Format::R16G16B16_SFLOAT:
		return 6;
	case Format::R32G32B32_SFLOAT:
		return 12;
	case Format::R32G32B32A32_SFLOAT:
		return 16;
	case Format::D32_SFLOAT:
		return 4;
	case Format::R32G32_UINT:
		return 8;
	case Format::R16G16_UNORM:
		return 4;
	case Format::R8_UNORM:
		return 1;
	case Format::R8G8_UNORM:
		return 2;
	case Format::R8G8B8A8_SRGB:
		return 4;
	case Format::R16G16B16A16_UNORM:
		return 8;
	}

	return 0;
}

static constexpr std::array<Format, 16> formatsSupportingDepth
{
	Format::D16_UNORM,
	Format::D16_UNORM_S8_UINT,
	Format::D24_UNORM_S8_UINT,
	Format::D32_SFLOAT_S8_UINT,
	Format::D32_SFLOAT,
};

static constexpr std::array<Format, 16> formatsSupportingStencil
{
	Format::S8_UINT,
	Format::D16_UNORM_S8_UINT,
	Format::D24_UNORM_S8_UINT,
	Format::D32_SFLOAT_S8_UINT
};

static constexpr bool formatSupportsDepth(Format format)
{
	for (const Format& depthFormat : formatsSupportingDepth)
	{
		if (format == depthFormat) return true;
	}

	return false;
}

static constexpr bool formatSupportsStencil(Format format)
{
	for (const Format& stencilFormat : formatsSupportingStencil)
	{
		if (format == stencilFormat) return true;
	}

	return false;
}

enum class ColorSpace : uint8_t
{
	NONE = 0,
	SRGB_NON_LINEAR = 1,
	SCSRGB_HDR_LINEAR = 2,
};

enum QueueFamily : uint8_t
{ 
	QF_GRAPHICS = 0,
	QF_TRANSFER = 1,
	QF_COMPUTE  = 2,
	QF_COUNT,
};

enum ImageLayout : uint8_t
{
	/* Based on : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageLayout.html */
	UNDEFINED = 0,
	GENERAL = 1,
	COLOR_ATTACHMENT = 2,
	DEPTH_STENCIL_ATTACHMENT = 3,
	DEPTH_STENCIL_READ_ONLY = 4,
	SHADER_READ_ONLY = 5,
	TRANSFER_SRC = 6,
	TRANSFER_DST = 7,
	DEPTH_ATTACHMENT = 8,
};

enum ImageAspect : uint8_t
{
	ASPECT_NONE = 0,
	ASPECT_COLOR = 1 << 0,
	ASPECT_DEPTH = 1 << 1,
	ASPECT_STENCIL = 1 << 2
};

enum class ShaderStage : uint8_t
{
	SHADER_STAGE_NONE = 0,
	SHADER_STAGE_VERTEX = 1 << 0,
	SHADER_STAGE_FRAGMENT = 1 << 1,
	SHADER_STAGE_COMPUTE = 1 << 2,
	SHADER_STAGE_ALL = 1 << 3
};

enum class PipelineStage : uint32_t
{
	TOP_OF_PIPE = 0x00000001,
	DRAW_INDIRECT = 0x00000002,
	VERTEX_INPUT = 0x00000004,
	VERTEX_SHADER = 0x00000008,
	TESSELLATION_CONTROL_SHADER = 0x00000010,
	TESSELLATION_EVALUATION_SHADER = 0x00000020,
	GEOMETRY_SHADER = 0x00000040,
	FRAGMENT_SHADER = 0x00000080,
	EARLY_FRAGMENT_TESTS = 0x00000100,
	LATE_FRAGMENT_TESTS = 0x00000200,
	COLOR_ATTACHMENT_OUTPUT = 0x00000400,
	COMPUTE_SHADER = 0x00000800,
	TRANSFER = 0x00001000,
	BOTTOM_OF_PIPE = 0x00002000,
	HOST = 0x00004000,
	ALL_GRAPHICS = 0x00008000,
	ALL_COMMANDS = 0x00010000,
};

enum ShaderStageFlag : uint32_t
{
	SHADER_STAGE_NONE = 0,
	SHADER_STAGE_VERTEX = 1 << 0,
	SHADER_STAGE_FRAGMENT = 1 << 1,
	SHADER_STAGE_COMPUTE = 1 << 2,
	SHADER_STAGE_ALL = 1 << 3
};

enum class PrimitiveTopology : uint8_t
{
	POINT_LIST = 0,
	LINE_LIST = 1,
	LINE_STRIP = 2,
	TRIANGLE_LIST = 3,
	TRIANGLE_STRIP = 4,
	TRIANGLE_FAN = 5,
	LINE_LIST_WITH_ADJACENCY = 6,
	LINE_STRIP_WITH_ADJACENCY = 7,
	TRIANGLE_LIST_WITH_ADJACENCY = 8,
	TRIANGLE_STRIP_WITH_ADJACENCY = 9,
	PATCH_LIST = 10,
};

enum class PolygonMode : uint8_t
{
	FILL = 0,
	LINE = 1,
	POINT = 2,
};

enum class CullMode : uint8_t
{
	NONE = 0,
	FRONT = 1,
	BACK = 2,
};

enum class FrontFace : uint8_t
{
	COUNTER_CLOCKWISE = 0,
	CLOCKWISE = 1,
};

enum class CompareOp : uint8_t
{
	NEVER = 0,
	LESS = 1,
	EQUAL = 2,
	LESS_EQUAL = 3,
	GREATER = 4,
	NOT_EQUAL = 5,
	GREATER_EQUAL = 6,
	ALWAYS = 7
};

/* Specifying what happens to the stored stencil value if this or certain subsequent tests fail or pass */
enum class StencilOp : uint8_t
{
	KEEP = 0,
	ZERO = 1,
	REPLACE = 2,
	INCREMENT_AND_CLAMP = 3,
	DECREMENT_AND_CLAMP = 4,
	INVERT = 5,
	INCREMENT_AND_WRAP = 6,
	DECREMENT_AND_WRAP = 7,
};

enum class BlendFactor : uint8_t
{
	ZERO = 0,
	ONE = 1,
	SRC_COLOR = 2,
	ONE_MINUS_SRC_COLOR = 3,
	DST_COLOR = 4,
	ONE_MINUS_DST_COLOR = 5,
	SRC_ALPHA = 6,
	ONE_MINUS_SRC_ALPHA = 7,
	DST_ALPHA = 8,
	ONE_MINUS_DST_ALPHA = 9,
	CONSTANT_COLOR = 10,
	ONE_MINUS_CONSTANT_COLOR = 11,
	CONSTANT_ALPHA = 12,
	ONE_MINUS_CONSTANT_ALPHA = 13,
	SRC_ALPHA_SATURATE = 14,
	SRC1_COLOR = 15,
	ONE_MINUS_SRC1_COLOR = 16,
	SRC1_ALPHA = 17,
	ONE_MINUS_SRC1_ALPHA = 18,
};

enum class BlendOp : uint8_t
{
	ADD = 0,
	SUBTRACT = 1,
	REVERSE_SUBTRACT = 2,
	MIN = 3,
	MAX = 4,
};

enum ColorComponent : uint8_t
{
	COLOR_COMPONENT_RED = 1 << 0,
	COLOR_COMPONENT_GREEN = 1 << 1,
	COLOR_COMPONENT_BLUE = 1 << 2,
	COLOR_COMPONENT_ALPHA = 1 << 3,
	COLOR_COMPONENT_ALL = (((COLOR_COMPONENT_RED | COLOR_COMPONENT_GREEN) | COLOR_COMPONENT_BLUE) | COLOR_COMPONENT_ALPHA),
};

enum class LogicOp : uint8_t
{
	CLEAR = 0,
	AND = 1,
	AND_REVERSE = 2,
	COPY = 3,
	AND_INVERTED = 4,
	NO_OP = 5,
	XOR = 6,
	OR = 7,
	NOR = 8,
	EQUIVALENT = 9,
	INVERT = 10,
	OR_REVERSE = 11,
	COPY_INVERTED = 12,
	OR_INVERTED = 13,
	NAND = 14,
	SET = 15,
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

enum class AttachmentType
{
	COLOR_ATTACHMENT,
	DEPTH_ATTACHMENT,
	DEPTH_STENCIL_ATTACHMENT,
};

enum class AttachmentLoadOp
{
	LOAD,
	CLEAR,
	DONT_CARE
};

enum class AttachmentStoreOp
{
	STORE,
	DONT_CARE
};