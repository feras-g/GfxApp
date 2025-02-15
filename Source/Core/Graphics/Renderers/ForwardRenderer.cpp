#include "ForwardRenderer.hpp"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Util/Utils.h>

void ForwardRenderer::init(RenderBackend& renderBackend, CommonRenderResources& rendererCommon, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges)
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
	m_StaticMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "StaticMesh.vert.hlsl" };
	renderBackend.createShader(m_StaticMeshVertexShader);

	m_SkinnedMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "SkinnedMesh.vert.hlsl" };
	renderBackend.createShader(m_SkinnedMeshVertexShader);

	m_FragmentShader.desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT, .shaderFilename = "ForwardRendering.frag.hlsl" };
	renderBackend.createShader(m_FragmentShader);

	m_bShadersCreated = true;
}

void ForwardRenderer::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges)
{
	ENGINE_ASSERT(m_bShadersCreated);

	FrontFace frontFace = FrontFace::COUNTER_CLOCKWISE;
	CullMode cullMode = CullMode::BACK;

	/* Static mesh graphics pipeline */
	m_StaticMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline";
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(StaticMeshVertex_PosNormalTexCoord::bindings);
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(StaticMeshVertex_PosNormalTexCoord::attributes);
	m_StaticMeshGraphicsPipeline.desc.VS = m_StaticMeshVertexShader.gfxApiResourceHandle;
	m_StaticMeshGraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_StaticMeshGraphicsPipeline.desc.descriptorSetLayouts.assign(descriptorSetLayouts.begin(), descriptorSetLayouts.end());
	m_StaticMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;
	renderBackend.createGraphicsPipeline(m_StaticMeshGraphicsPipeline, m_RenderPassDesc);

	/* Skinned mesh graphics pipeline */
	m_SkinnedMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline";
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(SkinnedMeshVertex_PosNormalTexCoord::bindings);
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(SkinnedMeshVertex_PosNormalTexCoord::attributes);
	m_SkinnedMeshGraphicsPipeline.desc.VS = m_SkinnedMeshVertexShader.gfxApiResourceHandle;
	m_SkinnedMeshGraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_SkinnedMeshGraphicsPipeline.desc.descriptorSetLayouts.assign(descriptorSetLayouts.begin(), descriptorSetLayouts.end());
	m_SkinnedMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;

	renderBackend.createGraphicsPipeline(m_SkinnedMeshGraphicsPipeline, m_RenderPassDesc);

	m_bGraphicsPipelineCreated = true;
}
