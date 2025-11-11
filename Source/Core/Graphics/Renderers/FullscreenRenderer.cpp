#include "FullscreenRenderer.hpp"

#include "FullscreenRenderer.hpp"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>

void FullscreenRenderer::Init(RenderBackend& renderBackend, const RendererResources& RendererResources)
{
	m_RendererResources = RendererResources;

	CreateShaders(renderBackend);
	CreatePipelines(renderBackend);
}

void FullscreenRenderer::Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet)
{
	ViewportDesc viewport { 0.0f, 0.0f, (float)renderBackend.swapchain->desc.width, (float)renderBackend.swapchain->desc.height };
	Rect scissor{ 0, 0, renderBackend.swapchain->desc.width, renderBackend.swapchain->desc.height };

	renderBackend.BindPipeline(cmdBuffer, m_RendererResources.graphicsPipeline);
	renderBackend.BindDescriptorSet(cmdBuffer, 0, m_RendererResources.graphicsPipeline, descriptorSet);
	renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);
	renderBackend.SetViewports(1, &viewport);
	renderBackend.SetScissors(1, &scissor);
	renderBackend.Draw(3, 1, 0, 0);
}

void FullscreenRenderer::CreateShaders(RenderBackend& renderBackend)
{
	m_RendererResources.vertexShader.debugName = "Vertex Shader TriangleFullscreen";
	m_RendererResources.vertexShader.desc.shaderFilename = "TriangleFullscreen.vert.hlsl";
	renderBackend.CreateShader(m_RendererResources.vertexShader);
	ENGINE_ASSERT(m_RendererResources.vertexShader.IsValid());

	ENGINE_ASSERT(m_RendererResources.fragmentShader.desc.shaderFilename != nullptr);
	renderBackend.CreateShader(m_RendererResources.fragmentShader);

	ENGINE_ASSERT(m_RendererResources.fragmentShader.IsValid());
}

void FullscreenRenderer::CreatePipelines(RenderBackend& renderBackend)
{
	ENGINE_ASSERT(m_RendererResources.vertexShader.IsValid());
	ENGINE_ASSERT(m_RendererResources.fragmentShader.IsValid());

	RenderPassDesc swapchainRenderPassDesc;
	swapchainRenderPassDesc.colorFormats = { renderBackend.swapchain->desc.format };
	
	GraphicsPipeline& pipeline = m_RendererResources.graphicsPipeline;
	pipeline.debugName = "Fullscreen Renderer Pipeline";
	/* pipeline doesn't use vertex input state */
	pipeline.desc.VS = m_RendererResources.vertexShader.GetGfxApiResourceHandle();
	pipeline.desc.FS = m_RendererResources.fragmentShader.GetGfxApiResourceHandle();

	for (DescriptorSet& descriptorSet : m_RendererResources.descriptorSets)
	{
		pipeline.desc.descriptorSetLayouts.push_back(descriptorSet.GetLayout());
	}
	pipeline.desc.pushConstantRanges.assign(m_RendererResources.pushConstantRanges.begin(), m_RendererResources.pushConstantRanges.end());
	pipeline.desc.rasterizationState.frontFace = FrontFace::COUNTER_CLOCKWISE;
	pipeline.desc.rasterizationState.cullMode = CullMode::BACK;
	pipeline.desc.renderPassDesc = swapchainRenderPassDesc;
	renderBackend.CreateGraphicsPipeline(pipeline);
}
