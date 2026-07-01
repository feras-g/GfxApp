#ifndef GFXAPP_CORE_INCLUDE_MISC_GEOMETRYTYPES_HPP
#define GFXAPP_CORE_INCLUDE_MISC_GEOMETRYTYPES_HPP

/* Defines common geometry types */

#include <stdint.h>

struct Rect
{
	int xOffset = 0;
	int yOffset = 0;
	uint32_t width = 0;
	uint32_t height = 0;
};

#endif  // GFXAPP_CORE_INCLUDE_MISC_GEOMETRYTYPES_HPP
