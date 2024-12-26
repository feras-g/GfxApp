#include "FullscreenPass.h"

void FullscreenQuadRenderer::init(RenderBackend& renderBackend)
{
	m_ViewportDesc.width = m_ScissorDesc.width = renderBackend.getSwapchainWidth();
	m_ViewportDesc.height = m_ScissorDesc.height = renderBackend.getSwapchainHeight();
	m_RenderPassDesc.colorFormats = { renderBackend.getSwapchainFormat() };

	createShaders(renderBackend);
	createGraphicsPipeline(renderBackend);
}

void FullscreenQuadRenderer::render(RenderBackend& renderBackend, CommandBuffer& cmdBuffer)
{
	renderBackend.bindPipeline(cmdBuffer, m_GraphicsPipeline);
	renderBackend.bindDescriptorSet(cmdBuffer, 0, m_GraphicsPipeline, descriptorSets[0]);
	renderBackend.draw(3, 0, 1, 0);
}

void FullscreenQuadRenderer::createShaders(RenderBackend& renderBackend)
{
	m_VertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "FullscreenTriangle.vert.hlsl" };
	renderBackend.createShader(m_VertexShader);
}

void FullscreenQuadRenderer::createGraphicsPipeline(RenderBackend& renderBackend)
{
	m_GraphicsPipeline.debugName = "Fullscreen Renderer Pipeline";
	m_GraphicsPipeline.desc.vertexInputState.vertexBindings = {};
	m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = {};
	m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.FS = fragmentShader.gfxApiResourceHandle;
	for (const DescriptorSet& set : descriptorSets)
	{
		m_GraphicsPipeline.desc.descriptorSetLayouts.push_back(set.desc.layout);
	}
	renderBackend.createGraphicsPipeline(m_GraphicsPipeline, m_RenderPassDesc);
	m_bGraphicsPipelineCreated = true;
}
