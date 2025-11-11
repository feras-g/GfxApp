#pragma once

#include "FullscreenRenderer.hpp"

#include <Core/Graphics/CommandBuffer.hpp>

class RenderBackend;
struct CommonRendererResources;

/* Renders the offscreen color attachments (or any other speicified attachment) to the swapchain using a fullscreen quad */

class BlitRenderer
{
public:
	void Init(RenderBackend& renderBackend, const CommonRendererResources& commonRendererResources);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
private:
	FullscreenRenderer m_FullscreenRenderer;
	RendererResources m_RendererResources;
};