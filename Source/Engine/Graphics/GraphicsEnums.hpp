#pragma once

#include <cstdint>

/* Contains cross-API enums */

enum class Format
{
	NONE,
	R8G8B8A8_UNORM,
};

enum class ColorSpace
{
	NONE,
	SRGB_NON_LINEAR,
	SCSRGB_HDR_LINEAR,
};

enum QueueFamily
{ 
	GRAPHICS, 
	COMPUTE,
	TRANSFER,
	COUNT,
};

enum ImageLayout
{
	/* Based on : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkImageLayout.html */
	SHADER_READ_ONLY = 1 << 0, // read-only access in a shader as a sampled image, combined image/sampler, or input attachment
	COLOR_ATTACHMENT = 1 << 1,
	DEPTH_STENCIL_ATTACHMENT = 1 << 2,
};

enum class ShaderStage
{
	VERTEX,
	FRAGMENT,
	COMPUTE,
	COUNT,
};

enum class PrimitiveTopology
{
	TRIANGLE_LIST,
	LINE_LIST,
};