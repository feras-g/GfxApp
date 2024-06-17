#pragma once

#include <cstdint>

/* Contains cross-API enums */

enum class Format : uint32_t
{
	NONE = 0,
	R8G8B8A8_UNORM = 1,
};

enum class ColorSpace : uint32_t
{
	NONE = 0,
	SRGB_NON_LINEAR = 1,
	SCSRGB_HDR_LINEAR = 2,
};

enum QueueFamily : uint32_t
{ 
	GRAPHICS = 0,
	COMPUTE  = 1,
	TRANSFER = 2,
	COUNT,
};

enum ImageLayout : uint32_t
{
	/* Based on : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageLayout.html */
	SHADER_READ_ONLY = 1 << 0, // read-only access in a shader as a sampled image, combined image/sampler, or input attachment
	COLOR_ATTACHMENT = 1 << 1,
	DEPTH_STENCIL_ATTACHMENT = 1 << 2,
};

enum class ShaderStage : uint32_t
{
	VERTEX = 0,
	FRAGMENT = 1,
	COMPUTE = 2,
	COUNT,
};

enum class PrimitiveTopology : uint32_t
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

enum class FillMode : uint32_t
{
	FILL = 0,
	LINE = 1,
	POINT = 2,
};

enum class CullMode : uint32_t
{
	NONE = 0,
	FRONT = 1,
	BACK = 2,
};

enum class FrontFace : uint32_t
{
	COUNTER_CLOCKWISE = 0,
	CLOCKWISE = 1,
};

enum class CompareOp : uint32_t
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
enum class StencilOp : uint32_t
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