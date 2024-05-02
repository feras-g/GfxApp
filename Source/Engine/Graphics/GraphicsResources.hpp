#pragma once

#include <Engine/Graphics/GraphicsEnums.hpp>

#include <memory>

/* Contains cross-API graphics resource description */

/* Generic object for a Graphics API resource
 * 
 * gfx_api_object is a pointer to the specialized Graphics API resource
 */
struct GraphicsResource
{
	void* gfx_api_object = nullptr;
	virtual ~GraphicsResource() = default;
};

struct Swapchain : GraphicsResource
{
	uint32_t width = 0;
	uint32_t height = 0;
	uint32_t bufferCount = 2;
	Format format = Format::R8G8B8A8_UNORM;
	ColorSpace colorSpace = ColorSpace::SRGB_NON_LINEAR;
};

struct CommandBuffer : GraphicsResource
{

};