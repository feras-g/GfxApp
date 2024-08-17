#pragma once

#include <stdint.h>

/*	
 *	https://giordi91.github.io/post/resourcesystem/
 *	https://floooh.github.io/2018/06/17/handles-vs-pointers.html 
 */

static constexpr uint32_t invalidHandle = 0xFFFFFFFF;

struct ResourceHandle
{
	/* 
	 * The first 16 bits store the array index to lookup an item in a resource manager's array (2^16 = 65536 indices)
	 * The remaining 16 bits store a magic number to uniquely identify an item
	 * 
	 * If the handle is converted to a pointer and used to lookup an item, the pointer's magic number is compared against
	 * to pointed item's, if both match, the pointer is valid, otherwise the pointed item
	 * might have been reused (magic number don't match) or destroyed (handle has invalid value) or .
	 */
	uint32_t index : 16 = 0xFFFF;
	uint32_t magicNumber : 16 = 0xFFFF;

	bool isValid() { return static_cast<uint32_t>(index | magicNumber) != invalidHandle; }
};
