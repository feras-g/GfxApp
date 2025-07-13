#include "FullscreenRenderer.hpp"

#include "FullscreenRenderer.hpp"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>

void FullscreenRenderer::Init(RenderBackend& renderBackend, const RendererDesc& rendererDesc)
{
	m_RendererDesc = rendererDesc;

	CreateShaders(renderBackend);
	CreatePipelines(renderBackend);
}

void FullscreenRenderer::Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet)
{
	ViewportDesc viewport { 0.0f, 0.0f, (float)renderBackend.swapchain->desc.width, (float)renderBackend.swapchain->desc.height };
	Rect scissor{ 0, 0, renderBackend.swapchain->desc.width, renderBackend.swapchain->desc.height };

	renderBackend.BindPipeline(cmdBuffer, m_RendererDesc.graphicsPipeline);
	renderBackend.BindDescriptorSet(cmdBuffer, 0, m_RendererDesc.graphicsPipeline, descriptorSet);
	renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);
	renderBackend.SetViewports(1, &viewport);
	renderBackend.SetScissors(1, &scissor);
	renderBackend.Draw(3, 1, 0, 0);
}

void FullscreenRenderer::CreateShaders(RenderBackend& renderBackend)
{
	m_RendererDesc.vertexShader.debugName = "Vertex Shader TriangleFullscreen";
	m_RendererDesc.vertexShader.desc.shaderFilename = "TriangleFullscreen.vert.hlsl";
	renderBackend.CreateShader(m_RendererDesc.vertexShader);
	ENGINE_ASSERT(m_RendererDesc.vertexShader.IsValid());

	ENGINE_ASSERT(m_RendererDesc.fragmentShader.desc.shaderFilename != nullptr);
	renderBackend.CreateShader(m_RendererDesc.fragmentShader);

	ENGINE_ASSERT(m_RendererDesc.fragmentShader.IsValid());
}

void FullscreenRenderer::CreatePipelines(RenderBackend& renderBackend)
{
	ENGINE_ASSERT(m_RendererDesc.vertexShader.IsValid());
	ENGINE_ASSERT(m_RendererDesc.fragmentShader.IsValid());

	RenderPassDesc swapchainRenderPassDesc;
	swapchainRenderPassDesc.colorFormats = { renderBackend.swapchain->desc.format };
	
	GraphicsPipeline& pipeline = m_RendererDesc.graphicsPipeline;
	pipeline.debugName = "Fullscreen Renderer Pipeline";
	/* pipeline doesn't use vertex input state */
	pipeline.desc.VS = m_RendererDesc.vertexShader.GetGfxApiResourceHandle();
	pipeline.desc.FS = m_RendererDesc.fragmentShader.GetGfxApiResourceHandle();

	for (DescriptorSet& descriptorSet : m_RendererDesc.descriptorSets)
	{
		pipeline.desc.descriptorSetLayouts.push_back(descriptorSet.GetLayout());
	}
	pipeline.desc.pushConstantRanges.assign(m_RendererDesc.pushConstantRanges.begin(), m_RendererDesc.pushConstantRanges.end());
	pipeline.desc.rasterizationState.frontFace = FrontFace::COUNTER_CLOCKWISE;
	pipeline.desc.rasterizationState.cullMode = CullMode::BACK;
	pipeline.desc.renderPassDesc = swapchainRenderPassDesc;
	renderBackend.CreateGraphicsPipeline(pipeline);
}
