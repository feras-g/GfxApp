#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_EXTENT_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_EXTENT_HPP

#include <cstdint>

struct Extent2D
{
    uint32_t    width;
    uint32_t    height;
};

struct Extent3D
{
	uint32_t    width;
	uint32_t    height;
	uint32_t    depth;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_EXTENT_HPP