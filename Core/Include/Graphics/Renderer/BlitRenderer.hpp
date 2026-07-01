#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_BLITRENDERER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_BLITRENDERER_HPP

#include "FullscreenRenderer.hpp"

#include "Graphics/CommandBuffer.hpp"

class RenderBackend;
struct Frame;

/* Renders the offscreen color attachments (or any other speicified attachment) to the swapchain using a fullscreen quad */

class BlitRenderer
{
public:
	void Init(RenderBackend& renderBackend, std::span<Frame> frames);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
private:
	FullscreenRenderer m_FullscreenRenderer;
	RendererResources m_RendererResources;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_BLITRENDERER_HPP
