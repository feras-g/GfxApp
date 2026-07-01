#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_FULLSCREENRENDERER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_FULLSCREENRENDERER_HPP

#include "RendererBase.hpp"

/* Use this to render to a fullscreen quad displayed by the swapchain */

class FullscreenRenderer
{
public:
	void Init(RenderBackend& renderBackend, const RendererResources& RendererResources);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet);
private:
	RendererResources m_RendererResources;
	virtual void CreateShaders(RenderBackend& renderBackend);
	virtual void CreatePipelines(RenderBackend& renderBackend);
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_FULLSCREENRENDERER_HPP
