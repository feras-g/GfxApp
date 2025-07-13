#pragma once

#include <numeric>
#include <Core/Graphics/GraphicsApiResource.hpp>
#include <Core/Graphics/GraphicsEnums.hpp>

/* Based on https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkBufferUsageFlagBits.html */
enum BufferUsage
{
	BU_INVALID = 0,
	BU_TRANSFER_SRC = 0x00000001,
	BU_TRANSFER_DST = 0x00000002,
	BU_UNIFORM_TEXEL_BUFFER = 0x00000004,
	BU_STORAGE_TEXEL_BUFFER = 0x00000008,
	BU_UNIFORM_BUFFER = 0x00000010,
	BU_STORAGE_BUFFER = 0x00000020,
	BU_INDEX_BUFFER = 0x00000040,
	BU_VERTEX_BUFFER = 0x00000080,
	BU_INDIRECT_BUFFER = 0x00000100,
};

struct BufferDesc
{
	/* Size in bytes of the buffer to be created */
	uint32_t sizeBytes = 0;

	MemoryType memoryTypeFlags = MemoryType::MEMORY_TYPE_DEVICE_LOCAL;

	BufferUsage usageFlags = BU_INVALID;
};

struct Buffer : GraphicsApiResource
{
	BufferDesc desc;

	/* Host accessible pointer to GPU memory. Buffers are persistently mapped */
	bool isMapped = false;
	void* mapPtr = nullptr;
};