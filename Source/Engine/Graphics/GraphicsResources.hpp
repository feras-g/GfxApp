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
	std::unique_ptr<void> gfx_api_object;
	virtual ~GraphicsResource() = default;
};

struct Swapchain : GraphicsResource
{
	uint32_t width;
	uint32_t height;
	uint32_t bufferCount = 2;
	Format format;
};