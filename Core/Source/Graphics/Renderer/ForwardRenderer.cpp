#include "Graphics/Renderer/ForwardRenderer.hpp"

#include "Graphics/Mesh.hpp"
#include "Graphics/VertexDesc.hpp"
#include "Graphics/Gltf.hpp"
#include "Graphics/LightingManager.hpp"
#include "Graphics/Frame.hpp"
#include "Graphics/PushConstantRange.hpp"
#include "Graphics/RenderBackend/RenderBackend.hpp"
#include "Graphics/Model.hpp"

void ForwardRenderer::Init(RenderBackend& renderBackend, const RendererAttachments& rendererAttachments)
{

}

void ForwardRenderer::Init(RenderBackend& renderBackend, std::span<Frame> frames, const std::vector<PushConstantRange>& pushConstantRanges)
{
	m_ViewportDesc.width = (float)frames[0].config.renderWidth;
	m_ViewportDesc.height = (float)frames[0].config.renderHeight;

	m_ScissorDesc.width = (uint32_t)m_ViewportDesc.width;
	m_ScissorDesc.height = (uint32_t)m_ViewportDesc.height;

	for (uint32_t i = 0; i < NUM_FRAMES_IN_FLIGHT; i++)
	{
		m_ColorAttachments[i] = &frames[i].attachments.color;
		m_DepthAttachments[i] = &frames[i].attachments.depth;
	}

	CreateRenderPass();
	CreateShaders(renderBackend);
	CreateGraphicsPipeline(renderBackend, frames, pushConstantRanges);
}

void ForwardRenderer::BeginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	renderBackend.SetViewports(1, &m_ViewportDesc);
	renderBackend.SetScissors(1, &m_ScissorDesc);

	uint32_t frameIndex = renderBackend.GetCurrentFrameIndex();

	std::array<RenderPassAttachment, 2> attachments{ *m_ColorAttachments[frameIndex], *m_DepthAttachments[frameIndex] };

	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_ColorAttachments[frameIndex]->texture, ImageLayout::COLOR_ATTACHMENT);
	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_DepthAttachments[frameIndex]->texture, ImageLayout::DEPTH_ATTACHMENT);

	renderBackend.beginRenderPass(attachments);
}

void ForwardRenderer::EndRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	renderBackend.endRenderPass();
	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_ColorAttachments[renderBackend.GetCurrentFrameIndex()]->texture, ImageLayout::SHADER_READ_ONLY);
	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_DepthAttachments[renderBackend.GetCurrentFrameIndex()]->texture, ImageLayout::SHADER_READ_ONLY);
}

void ForwardRenderer::displayUI()
{

}

void ForwardRenderer::Destroy()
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

void ForwardRenderer::CreateRenderPass()
{
	m_RendererResources.renderPassDesc.colorFormats = { m_ColorAttachments[0]->getFormat() };
	m_RendererResources.renderPassDesc.depthStencilFormat = m_DepthAttachments[0]->getFormat();
}

void ForwardRenderer::CreateShaders(RenderBackend& renderBackend)
{
	RendererBase::CreateShaders(renderBackend);

	m_RendererResources.fragmentShader.debugName = "FragmentForwardPass.frag.hlsl";
	m_RendererResources.fragmentShader.desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT, .shaderFilename = "FragmentForwardPass.frag.hlsl" };
	renderBackend.CreateShader(m_RendererResources.fragmentShader);
}

void ForwardRenderer::CreateGraphicsPipeline(RenderBackend& renderBackend, std::span<Frame> frames, const std::vector<PushConstantRange>& pushConstantRanges)
{
	FrontFace frontFace = FrontFace::COUNTER_CLOCKWISE;
	CullMode cullMode = CullMode::BACK;

	/* Static mesh graphics pipeline */
	m_StaticMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline (Static Mesh)";
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(StaticMeshVertex::bindings);
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(StaticMeshVertex::attributes);
	m_StaticMeshGraphicsPipeline.desc.VS = m_StaticMeshVertexShader.GetGfxApiResourceHandle();
	m_StaticMeshGraphicsPipeline.desc.FS = m_RendererResources.fragmentShader.GetGfxApiResourceHandle();
	m_StaticMeshGraphicsPipeline.desc.descriptorSetLayouts = { Frame::GetOrCreateFrameDataDescriptorSetLayout(renderBackend), Mesh::GetOrCreateDescriptorSetLayout(renderBackend), LightingManager::GetOrCreateDescriptorSetLayout(renderBackend)};
	m_StaticMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;
	m_StaticMeshGraphicsPipeline.desc.renderPassDesc = m_RendererResources.renderPassDesc;
	renderBackend.CreateGraphicsPipeline(m_StaticMeshGraphicsPipeline);

	/* Skinned mesh graphics pipeline */
	m_SkinnedMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline (Skinned Mesh)";
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(SkinnedMeshVertex::bindings);
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(SkinnedMeshVertex::attributes);
	m_SkinnedMeshGraphicsPipeline.desc.VS = m_SkinnedMeshVertexShader.GetGfxApiResourceHandle();
	m_SkinnedMeshGraphicsPipeline.desc.FS = m_RendererResources.fragmentShader.GetGfxApiResourceHandle();
	m_SkinnedMeshGraphicsPipeline.desc.descriptorSetLayouts = { Frame::GetOrCreateFrameDataDescriptorSetLayout(renderBackend), Mesh::GetOrCreateDescriptorSetLayout(renderBackend), LightingManager::GetOrCreateDescriptorSetLayout(renderBackend), Mesh::GetOrCreateSkinnedMeshDescriptorSetLayout(renderBackend) };
	m_SkinnedMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;
	m_SkinnedMeshGraphicsPipeline.desc.renderPassDesc = m_RendererResources.renderPassDesc;
	renderBackend.CreateGraphicsPipeline(m_SkinnedMeshGraphicsPipeline);
}

void ForwardRenderer::CreatePipelines(RenderBackend& renderBackend)
{

}
