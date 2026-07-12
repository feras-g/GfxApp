#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_SEMAPHORE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_SEMAPHORE_HPP

#include <Graphics/GraphicsResource.hpp>

enum SemaphoreType
{
	SEMAPHORE_BINARY = 0,
};

struct SemaphoreDesc
{
	SemaphoreType type = SEMAPHORE_BINARY;
};

struct Semaphore : GraphicsResource
{
	SemaphoreDesc desc;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_SEMAPHORE_HPP