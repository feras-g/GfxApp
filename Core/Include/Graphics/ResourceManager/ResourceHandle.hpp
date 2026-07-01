#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RESOURCEMANAGER_RESOURCEHANDLE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RESOURCEMANAGER_RESOURCEHANDLE_HPP

#include <stdint.h>
#include <iomanip>
#include <Utils/Logger.hpp>
/*	
 *	https://giordi91.github.io/post/resourcesystem/
 *	https://floooh.github.io/2018/06/17/handles-vs-pointers.html 
 */

static constexpr uint32_t kInvalidHandle = 0xFFFFFFFF;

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
	uint16_t index = 0xFFFF;
	uint16_t magicNumber = 0xFFFF;

	uint32_t getHandle() const { return (uint32_t)(index << 16) | (uint32_t)(magicNumber); }
	bool IsValid() const { return  getHandle() != kInvalidHandle; }
	static constexpr ResourceHandle InvalidHandle() 
	{ 
		constexpr ResourceHandle invalid{ .index = 0xFFFF, .magicNumber = 0xFFFF }; 
		return invalid;
	}
};

template<>
struct std::hash<ResourceHandle>
{
	std::size_t operator()(const ResourceHandle& s) const noexcept
	{
		return s.getHandle();
	}
};

constexpr bool operator==(const ResourceHandle& lhs, const ResourceHandle& rhs) { return lhs.index == rhs.index && lhs.magicNumber == rhs.magicNumber; }
constexpr bool operator!=(const ResourceHandle& lhs, const ResourceHandle& rhs) { return lhs.index != rhs.index && lhs.magicNumber != rhs.magicNumber; }


#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RESOURCEMANAGER_RESOURCEHANDLE_HPP
