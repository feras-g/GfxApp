#pragma once

#include <cstdint>

/* Contains defintions of all structures for graphics resources description */

struct SwapchainDesc
{
	uint32_t width;
	uint32_t height;
	Format format;
};

enum class Format
{
	NONE,
	R8G8B8A8_UNORM
};