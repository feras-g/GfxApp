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
