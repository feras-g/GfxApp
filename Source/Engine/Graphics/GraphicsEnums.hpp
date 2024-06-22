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
};

static constexpr std::array<Format, 16> formatsSupportingDepth
{
	Format::D16_UNORM,
	Format::D16_UNORM_S8_UINT,
	Format::D24_UNORM_S8_UINT,
	Format::D32_SFLOAT_S8_UINT
};

static constexpr std::array<Format, 16> formatsSupportingStencil
{
	Format::S8_UINT,
	Format::D16_UNORM_S8_UINT,
	Format::D24_UNORM_S8_UINT,
	Format::D32_SFLOAT_S8_UINT
};

static constexpr bool FormatSupportsDepth(Format format)
{
	for (const Format& depthFormat : formatsSupportingDepth)
	{
		if (format == depthFormat) return true;
	}

	return false;
}

static constexpr bool FormatSupportsStencil(Format format)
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
	GRAPHICS = 0,
	COMPUTE  = 1,
	TRANSFER = 2,
	COUNT,
};

enum ImageLayout : uint8_t
{
	/* Based on : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageLayout.html */
	SHADER_READ_ONLY = 1 << 0, // read-only access in a shader as a sampled image, combined image/sampler, or input attachment
	COLOR_ATTACHMENT = 1 << 1,
	DEPTH_STENCIL_ATTACHMENT = 1 << 2,
};

enum class ShaderStage : uint8_t
{
	VERTEX = 0,
	FRAGMENT = 1,
	COMPUTE = 2,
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

enum class FillMode : uint8_t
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