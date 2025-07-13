#pragma once

#include "RendererBase.hpp"

/* Use this to render to a fullscreen quad displayed by the swapchain */

class FullscreenRenderer
{
public:
	void Init(RenderBackend& renderBackend, const RendererDesc& rendererDesc);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet);
private:
	RendererDesc m_RendererDesc;
	virtual void CreateShaders(RenderBackend& renderBackend);
	virtual void CreatePipelines(RenderBackend& renderBackend);
};