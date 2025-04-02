#include "ForwardRenderer.hpp"

#include <Core/Graphics/VertexDesc.hpp>

void ForwardRenderer::init(RenderBackend& renderBackend, CommonRenderResources& rendererCommon, DescriptorSetLayout staticMeshLayout, DescriptorSetLayout skinnedMeshLayout, const std::vector<PushConstantRange>& pushConstantRanges)
{
	m_RenderWidth = rendererCommon.offscreenColorAttachment[0].texture.desc.width;
	m_RenderHeight = rendererCommon.offscreenColorAttachment[0].texture.desc.height;

	m_ViewportDesc.width = m_ScissorDesc.width = m_RenderWidth;
	m_ViewportDesc.height = m_ScissorDesc.height = m_RenderHeight;

	for (uint32_t i = 0; i < RenderBackend::NUM_FRAMES_IN_FLIGHT; i++)
	{
		m_ColorAttachments[i] = &rendererCommon.offscreenColorAttachment[i];
		m_DepthAttachments[i] = &rendererCommon.offscreenDepthAttachment[i];
	}

	createAttachments(renderBackend);
	createRenderPass(renderBackend);
	createShaders(renderBackend);
	createGraphicsPipeline(renderBackend, m_RenderPassDesc, rendererCommon, staticMeshLayout, skinnedMeshLayout, pushConstantRanges);

	m_bInitSuccess = true;
}

void ForwardRenderer::beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	m_bRenderPassStarted = true;

	renderBackend.setViewports(1, &m_ViewportDesc);
	renderBackend.setScissors(1, &m_ScissorDesc);

	uint32_t frameIndex = renderBackend.getCurrentFrameIndex();

	std::array<RenderPassAttachment, 2> attachments{ *m_ColorAttachments[frameIndex], *m_DepthAttachments[frameIndex] };

	renderBackend.addImageMemoryBarrier(cmdBuffer, m_ColorAttachments[frameIndex]->texture, ImageLayout::COLOR_ATTACHMENT);
	renderBackend.addImageMemoryBarrier(cmdBuffer, m_DepthAttachments[frameIndex]->texture, ImageLayout::DEPTH_ATTACHMENT);

	renderBackend.beginRenderPass(attachments);
}

void ForwardRenderer::endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	if (m_bRenderPassStarted)
	{
		renderBackend.endRenderPass();
		m_bRenderPassStarted = false;
		renderBackend.addImageMemoryBarrier(cmdBuffer, m_ColorAttachments[renderBackend.getCurrentFrameIndex()]->texture, ImageLayout::SHADER_READ_ONLY);
		renderBackend.addImageMemoryBarrier(cmdBuffer, m_DepthAttachments[renderBackend.getCurrentFrameIndex()]->texture, ImageLayout::SHADER_READ_ONLY);
	}
}

void ForwardRenderer::displayUI()
{

}

void ForwardRenderer::destroy()
{

}

Texture const& ForwardRenderer::getColorAttachmentTexture(uint32_t frameIndex)
{
	return m_ColorAttachments[frameIndex]->texture;
}

Texture const& ForwardRenderer::getDepthAttachmentTexture(uint32_t frameIndex)
{
	return m_DepthAttachments[frameIndex]->texture;
}

RenderPassAttachment const& ForwardRenderer::getColorAttachment(uint32_t frameIndex)
{
	return *m_ColorAttachments[frameIndex];
}

RenderPassAttachment const& ForwardRenderer::getDepthAttachment(uint32_t frameIndex)
{
	return *m_DepthAttachments[frameIndex];
}

void ForwardRenderer::createRenderPass(RenderBackend& renderBackend)
{
	m_RenderPassDesc.colorFormats = { m_ColorAttachments[0]->getFormat() };
	m_RenderPassDesc.depthStencilFormat = m_DepthAttachments[0]->getFormat();
	m_bRenderPassCreated = true;
}

void ForwardRenderer::createShaders(RenderBackend& renderBackend)
{
	m_StaticMeshVertexShader.debugName = "VertexStatic.vert.hlsl";
	m_StaticMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "VertexStatic.vert.hlsl" };
	renderBackend.createShader(m_StaticMeshVertexShader);

	m_SkinnedMeshVertexShader.debugName = "VertexSkinned.vert.hlsl";
	m_SkinnedMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "VertexSkinned.vert.hlsl" };
	renderBackend.createShader(m_SkinnedMeshVertexShader);

	m_FragmentShader.debugName = "FragmentForwardPass.frag.hlsl";
	m_FragmentShader.desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT, .shaderFilename = "FragmentForwardPass.frag.hlsl" };
	renderBackend.createShader(m_FragmentShader);

	m_bShadersCreated = true;
}

void ForwardRenderer::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, CommonRenderResources& rendererCommon, DescriptorSetLayout staticMeshDescriptorSetLayout, DescriptorSetLayout skinnedMeshDescriptorSetLayout, const std::vector<PushConstantRange>& pushConstantRanges)
{
	ENGINE_ASSERT(m_bShadersCreated);

	FrontFace frontFace = FrontFace::COUNTER_CLOCKWISE;
	CullMode cullMode = CullMode::BACK;

	/* Static mesh graphics pipeline */
	m_StaticMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline";
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(StaticMeshVertex::bindings);
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(StaticMeshVertex::attributes);
	m_StaticMeshGraphicsPipeline.desc.VS = m_StaticMeshVertexShader.gfxApiResourceHandle;
	m_StaticMeshGraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_StaticMeshGraphicsPipeline.desc.descriptorSetLayouts = { rendererCommon.perFrameDataDescriptorLayout, Mesh::getOrCreateDescriptorSetLayout(renderBackend), staticMeshDescriptorSetLayout};
	m_StaticMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;
	renderBackend.createGraphicsPipeline(m_StaticMeshGraphicsPipeline, m_RenderPassDesc);

	/* Skinned mesh graphics pipeline */
	m_SkinnedMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline";
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(SkinnedMeshVertex::bindings);
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(SkinnedMeshVertex::attributes);
	m_SkinnedMeshGraphicsPipeline.desc.VS = m_SkinnedMeshVertexShader.gfxApiResourceHandle;
	m_SkinnedMeshGraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_SkinnedMeshGraphicsPipeline.desc.descriptorSetLayouts = { rendererCommon.perFrameDataDescriptorLayout, Mesh::getOrCreateDescriptorSetLayout(renderBackend), skinnedMeshDescriptorSetLayout };
	m_SkinnedMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;

	renderBackend.createGraphicsPipeline(m_SkinnedMeshGraphicsPipeline, m_RenderPassDesc);

	m_bGraphicsPipelineCreated = true;
}
