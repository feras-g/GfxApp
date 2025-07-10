#pragma once

#include "FullscreenRenderer.hpp"

class FinalOutputRenderer
{
public:
	void Init(RenderBackend& renderBackend, const CommonRenderResources& rendererDesc);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
private:
	FullscreenRenderer m_FullscreenRenderer;
	RendererDesc m_RendererDesc;
};