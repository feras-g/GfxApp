#pragma once

#include "FullscreenRenderer.hpp"

#include <Core/Graphics/CommandBuffer.hpp>

class RenderBackend;
struct CommonRendererResources;

/* Use this to render an image to a fullscreen quad. */

class FinalOutputRenderer
{
public:
	void Init(RenderBackend& renderBackend, const CommonRendererResources& commonRendererResources);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
private:
	FullscreenRenderer m_FullscreenRenderer;
	RendererDesc m_RendererDesc;
};