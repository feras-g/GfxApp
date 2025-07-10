#pragma once

#include "RendererBase.hpp"

struct GraphicsPipelineObjects
{
	VertexShader vertexShader;
	FragmentShader fragmentShader;
	GraphicsPipeline graphicsPipeline;
};

class FullscreenRenderer
{
public:
	void Init(RenderBackend& renderBackend, const RendererDesc& rendererDesc);
	void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet);
private:
	RendererDesc m_RendererDesc;
	GraphicsPipelineObjects m_GraphicsPipelineObjects;
	virtual void CreateShaders(RenderBackend& renderBackend);
	virtual void CreatePipelines(RenderBackend& renderBackend);
};