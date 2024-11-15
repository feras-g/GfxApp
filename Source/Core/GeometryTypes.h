#pragma once

/* Defines common geometry types */

#include <stdint.h>

struct Rect
{
	int xOffset = 0;
	int yOffset = 0;
	uint32_t width = 0;
	uint32_t height = 0;
};