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