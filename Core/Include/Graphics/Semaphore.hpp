#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_SEMAPHORE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_SEMAPHORE_HPP

#ifndef SEMAPHORE_H
#define SEMAPHORE_H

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

#endif // !SEMAPHORE_H

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_SEMAPHORE_HPP