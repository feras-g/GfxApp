#include "ForwardRenderer.hpp"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Util/Utils.h>

void ForwardRenderer::init(RenderBackend& renderBackend, RendererCommon& rendererCommon, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges)
{
	m_RenderWidth = rendererCommon.offscreenColorAttachment.texture.desc.width;
	m_RenderHeight = rendererCommon.offscreenColorAttachment.texture.desc.height;

	m_ViewportDesc.width = m_ScissorDesc.width = m_RenderWidth;
	m_ViewportDesc.height = m_ScissorDesc.height = m_RenderHeight;

	m_Attachments[m_ColorAttachmentIndex] = &rendererCommon.offscreenColorAttachment;
	m_Attachments[m_DepthAttachmentIndex] = &rendererCommon.offscreenDepthAttachment;

	createAttachments(renderBackend);
	createRenderPass(renderBackend);
	createShaders(renderBackend);
	createGraphicsPipeline(renderBackend, m_RenderPassDesc, descriptorSetLayouts, pushConstantRanges);

	m_bInitSuccess = true;
}

void ForwardRenderer::beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	m_bRenderPassStarted = true;

	bindPipeline(renderBackend, cmdBuffer);
	renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL);
	renderBackend.setViewports(1, &m_ViewportDesc);
	renderBackend.setScissors(1, &m_ScissorDesc);

	std::array<RenderPassAttachment, 2> attachments{ *m_Attachments[m_ColorAttachmentIndex], *m_Attachments[m_DepthAttachmentIndex] };

	renderBackend.addImageMemoryBarrier(cmdBuffer, m_Attachments[m_ColorAttachmentIndex]->texture, ImageLayout::COLOR_ATTACHMENT);
	renderBackend.addImageMemoryBarrier(cmdBuffer, m_Attachments[m_DepthAttachmentIndex]->texture, ImageLayout::DEPTH_ATTACHMENT);

	renderBackend.beginRenderPass(attachments);
}

void ForwardRenderer::endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	if (m_bRenderPassStarted)
	{
		renderBackend.endRenderPass();
		m_bRenderPassStarted = false;
		renderBackend.addImageMemoryBarrier(cmdBuffer, m_Attachments[m_ColorAttachmentIndex]->texture, ImageLayout::SHADER_READ_ONLY);
		renderBackend.addImageMemoryBarrier(cmdBuffer, m_Attachments[m_DepthAttachmentIndex]->texture, ImageLayout::SHADER_READ_ONLY);
	}
}

void ForwardRenderer::displayUI()
{

}

void ForwardRenderer::destroy()
{

}

Texture const& ForwardRenderer::getColorAttachmentTexture()
{
	return m_Attachments[m_ColorAttachmentIndex]->texture;
}

Texture const& ForwardRenderer::getDepthAttachmentTexture()
{
	return m_Attachments[m_DepthAttachmentIndex]->texture;
}

RenderPassAttachment const& ForwardRenderer::getColorAttachment()
{
	return *m_Attachments[m_ColorAttachmentIndex];
}

RenderPassAttachment const& ForwardRenderer::getDepthAttachment()
{
	return *m_Attachments[m_DepthAttachmentIndex];
}

void ForwardRenderer::createRenderPass(RenderBackend& renderBackend)
{
	m_RenderPassDesc.colorFormats = { m_Attachments[m_ColorAttachmentIndex]->getFormat() };
	m_RenderPassDesc.depthStencilFormat = m_Attachments[m_DepthAttachmentIndex]->getFormat();
	m_bRenderPassCreated = true;
}

void ForwardRenderer::createShaders(RenderBackend& renderBackend)
{
	m_VertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "Default.vert.hlsl" };
	
	renderBackend.createShader(m_VertexShader);
	m_FragmentShader.desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT, .shaderFilename = "ForwardRendering.frag.hlsl" };

	renderBackend.createShader(m_FragmentShader);
	m_bShadersCreated = true;
}

void ForwardRenderer::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges)
{
	ENGINE_ASSERT(m_bShadersCreated);

	m_GraphicsPipeline.debugName = "Forward Renderer Pipeline";
	m_GraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(Vertex_PosNormalTexCoord::bindings);
	m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(Vertex_PosNormalTexCoord::attributes);
	m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.descriptorSetLayouts.assign(descriptorSetLayouts.begin(), descriptorSetLayouts.end());
	m_GraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	renderBackend.createGraphicsPipeline(m_GraphicsPipeline, m_RenderPassDesc);

	m_bGraphicsPipelineCreated = true;
}
