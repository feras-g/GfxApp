#pragma once

#include <cstdint>

/* Contains defintions of all structures for graphics resources description */

enum class Format
{
	NONE,
	R8G8B8A8_UNORM
};

struct SwapchainDesc
{
	uint32_t width;
	uint32_t height;
	uint32_t bufferCount = 2;
	Format format;
};