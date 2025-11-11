#pragma once

#include <Core/Graphics/Renderers/RendererBase.hpp>

enum PostFXType
{
	BLUR,
	COUNT
};

class PostFXRenderer : public RendererBase
{
public:
	virtual void Init(RenderBackend& renderBackend, const RendererAttachments& rendererAttachments);
	virtual void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet);

	void ApplyBlur(uint32_t blurSize = 1);
	void ApplyGrayscale();

private:
	RendererResources m_RendererResources;
	virtual void CreateShaders(RenderBackend& renderBackend);
	virtual void CreatePipelines(RenderBackend& renderBackend);
};