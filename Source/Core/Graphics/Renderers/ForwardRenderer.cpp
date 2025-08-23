#include "ForwardRenderer.hpp"

#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Graphics/Gltf.hpp>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/Graphics/CommonRendererResources.hpp>
#include <Core/Graphics/PushConstantRange.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/Model.hpp>

void ForwardRenderer::Init(RenderBackend& renderBackend, CommonRendererResources& rendererCommon, const std::vector<PushConstantRange>& pushConstantRanges)
{
	m_RenderWidth = rendererCommon.offscreenColorAttachment[0].texture.desc.width;
	m_RenderHeight = rendererCommon.offscreenColorAttachment[0].texture.desc.height;

	m_ViewportDesc.width = m_ScissorDesc.width = m_RenderWidth;
	m_ViewportDesc.height = m_ScissorDesc.height = m_RenderHeight;

	for (uint32_t i = 0; i < NUM_FRAMES_IN_FLIGHT; i++)
	{
		m_ColorAttachments[i] = &rendererCommon.offscreenColorAttachment[i];
		m_DepthAttachments[i] = &rendererCommon.offscreenDepthAttachment[i];
	}

	CreateRenderPass();
	CreateShaders(renderBackend);
	CreateGraphicsPipeline(renderBackend, rendererCommon, pushConstantRanges);
}

void ForwardRenderer::beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	renderBackend.SetViewports(1, &m_ViewportDesc);
	renderBackend.SetScissors(1, &m_ScissorDesc);

	uint32_t frameIndex = renderBackend.GetCurrentFrameIndex();

	std::array<RenderPassAttachment, 2> attachments{ *m_ColorAttachments[frameIndex], *m_DepthAttachments[frameIndex] };

	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_ColorAttachments[frameIndex]->texture, ImageLayout::COLOR_ATTACHMENT);
	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_DepthAttachments[frameIndex]->texture, ImageLayout::DEPTH_ATTACHMENT);

	renderBackend.beginRenderPass(attachments);
}

void ForwardRenderer::endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	renderBackend.endRenderPass();
	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_ColorAttachments[renderBackend.GetCurrentFrameIndex()]->texture, ImageLayout::SHADER_READ_ONLY);
	renderBackend.AddImageMemoryBarrier(cmdBuffer, m_DepthAttachments[renderBackend.GetCurrentFrameIndex()]->texture, ImageLayout::SHADER_READ_ONLY);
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

void ForwardRenderer::CreateRenderPass()
{
	m_RendererDesc.renderPassDesc.colorFormats = { m_ColorAttachments[0]->getFormat() };
	m_RendererDesc.renderPassDesc.depthStencilFormat = m_DepthAttachments[0]->getFormat();
}

void ForwardRenderer::CreateShaders(RenderBackend& renderBackend)
{
	m_StaticMeshVertexShader.debugName = "VertexStatic.vert.hlsl";
	m_StaticMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "VertexStatic.vert.hlsl" };
	renderBackend.CreateShader(m_StaticMeshVertexShader);

	m_SkinnedMeshVertexShader.debugName = "VertexSkinned.vert.hlsl";
	m_SkinnedMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "VertexSkinned.vert.hlsl" };
	renderBackend.CreateShader(m_SkinnedMeshVertexShader);

	m_RendererDesc.fragmentShader.debugName = "FragmentForwardPass.frag.hlsl";
	m_RendererDesc.fragmentShader.desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT, .shaderFilename = "FragmentForwardPass.frag.hlsl" };
	renderBackend.CreateShader(m_RendererDesc.fragmentShader);
}

void ForwardRenderer::CreateGraphicsPipeline(RenderBackend& renderBackend, CommonRendererResources& rendererCommon, const std::vector<PushConstantRange>& pushConstantRanges)
{
	FrontFace frontFace = FrontFace::COUNTER_CLOCKWISE;
	CullMode cullMode = CullMode::BACK;

	/* Static mesh graphics pipeline */
	m_StaticMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline (Static Mesh)";
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(StaticMeshVertex::bindings);
	m_StaticMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(StaticMeshVertex::attributes);
	m_StaticMeshGraphicsPipeline.desc.VS = m_StaticMeshVertexShader.GetGfxApiResourceHandle();
	m_StaticMeshGraphicsPipeline.desc.FS = m_RendererDesc.fragmentShader.GetGfxApiResourceHandle();
	m_StaticMeshGraphicsPipeline.desc.descriptorSetLayouts = { rendererCommon.perFrameDataDescriptorLayout, Mesh::GetOrCreateDescriptorSetLayout(renderBackend), LightingManager::GetOrCreateDescriptorSetLayout(renderBackend) };
	m_StaticMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_StaticMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;
	m_StaticMeshGraphicsPipeline.desc.renderPassDesc = m_RendererDesc.renderPassDesc;
	renderBackend.CreateGraphicsPipeline(m_StaticMeshGraphicsPipeline);

	/* Skinned mesh graphics pipeline */
	m_SkinnedMeshGraphicsPipeline.debugName = "Forward Renderer Pipeline (Skinned Mesh)";
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(SkinnedMeshVertex::bindings);
	m_SkinnedMeshGraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(SkinnedMeshVertex::attributes);
	m_SkinnedMeshGraphicsPipeline.desc.VS = m_SkinnedMeshVertexShader.GetGfxApiResourceHandle();
	m_SkinnedMeshGraphicsPipeline.desc.FS = m_RendererDesc.fragmentShader.GetGfxApiResourceHandle();
	m_SkinnedMeshGraphicsPipeline.desc.descriptorSetLayouts = { rendererCommon.perFrameDataDescriptorLayout, Mesh::GetOrCreateDescriptorSetLayout(renderBackend), LightingManager::GetOrCreateDescriptorSetLayout(renderBackend), Model::GetOrCreateSkinnedMeshDescriptorSetLayout(renderBackend) };
	m_SkinnedMeshGraphicsPipeline.desc.pushConstantRanges.assign(pushConstantRanges.begin(), pushConstantRanges.end());
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.frontFace = frontFace;
	m_SkinnedMeshGraphicsPipeline.desc.rasterizationState.cullMode = cullMode;
	m_SkinnedMeshGraphicsPipeline.desc.renderPassDesc = m_RendererDesc.renderPassDesc;
	renderBackend.CreateGraphicsPipeline(m_SkinnedMeshGraphicsPipeline);
}
