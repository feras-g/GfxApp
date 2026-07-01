#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_GRAPHICSRESOURCEIMPL_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_GRAPHICSRESOURCEIMPL_HPP

#include "Core/Include/Graphics/RenderBackend/RenderBackendContext.hpp"

struct GraphicsResourceImpl
{
	virtual void Destroy(const RenderBackendContext& context) = 0;
	/* Used by Resource managers to check if resource is valid */
	uint16_t magicNumber = 0xFFFF;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_GRAPHICSRESOURCEIMPL_HPP
