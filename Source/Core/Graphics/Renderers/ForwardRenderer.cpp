#include "ForwardRenderer.hpp"

#include <Core/Graphics/VertexDesc.hpp>
#include <Core/Util/Utils.h>

void ForwardRenderer::init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, uint32_t renderWidth, uint32_t renderHeight)
{
	m_OffscreenBufferWidth = renderWidth;
	m_OffscreenBufferHeight = renderHeight;

	m_ViewportDesc.width = m_ScissorDesc.width = m_OffscreenBufferWidth;
	m_ViewportDesc.height = m_ScissorDesc.height = m_OffscreenBufferHeight;

	createAttachments(renderBackend);
	createRenderPass(renderBackend);
	createShaders(renderBackend);
	createGraphicsPipeline(renderBackend, m_RenderPassDesc, descriptorSetLayouts);

	m_bInitSuccess = true;
}

void ForwardRenderer::init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, RenderPassAttachment colorAttachment, RenderPassAttachment depthAttachment)
{
	m_ViewportDesc.width = m_ScissorDesc.width = colorAttachment.texture.desc.width;
	m_ViewportDesc.height = m_ScissorDesc.height = colorAttachment.texture.desc.height;

	m_ColorFormat = colorAttachment.texture.desc.format;
	m_DepthFormat = depthAttachment.texture.desc.format;

	m_Attachments[m_ColorAttachmentIndex] = colorAttachment;
	m_Attachments[m_DepthAttachmentIndex] = depthAttachment;

	createRenderPass(renderBackend);
	createShaders(renderBackend);
	createGraphicsPipeline(renderBackend, m_RenderPassDesc, descriptorSetLayouts);

	m_bInitSuccess = true;
}

void ForwardRenderer::beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	m_bRenderPassStarted = true;

	renderBackend.setViewports(1, &m_ViewportDesc);
	renderBackend.setScissors(1, &m_ScissorDesc);
	renderBackend.beginRenderPass(std::span(m_Attachments));
}

void ForwardRenderer::endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	if (m_bRenderPassStarted)
	{
		renderBackend.endRenderPass();
		m_bRenderPassStarted = false;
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
	return m_OffscreenColorBuffer;
}

Texture const& ForwardRenderer::getDepthAttachmentTexture()
{
	return m_OffscreenDepthBuffer;
}

RenderPassAttachment const& ForwardRenderer::getColorAttachment()
{
	return m_Attachments[m_ColorAttachmentIndex];
}

RenderPassAttachment const& ForwardRenderer::getDepthAttachment()
{
	return m_Attachments[m_DepthAttachmentIndex];
}

void ForwardRenderer::createAttachments(RenderBackend& renderBackend)
{
	/* Depth attachment */
	m_OffscreenDepthBuffer.desc =
	{
		.width = m_OffscreenBufferWidth,
		.height = m_OffscreenBufferHeight,
		.format = m_DepthFormat,
		.imageLayout = ImageLayout::UNDEFINED,
		.imageAspect = ImageAspect::ASPECT_DEPTH,
		.imageType = ImageType::TEXTURE_2D,
		.imageUsage = ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT
	};
	renderBackend.createTexture(m_OffscreenDepthBuffer, nullptr, 0);

	/* Color attachment */
	m_OffscreenColorBuffer.desc =
	{
		.width = m_OffscreenBufferWidth,
		.height = m_OffscreenBufferHeight,
		.format = m_ColorFormat,
		.imageLayout = ImageLayout::UNDEFINED,
		.imageAspect = ImageAspect::ASPECT_COLOR,
		.imageType = ImageType::TEXTURE_2D,
		.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_COLOR_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
	};
	renderBackend.createTexture(m_OffscreenColorBuffer, nullptr, 0);
	m_Attachments[m_ColorAttachmentIndex] = RenderPassColorAttachment();
	m_Attachments[m_ColorAttachmentIndex].texture = m_OffscreenColorBuffer;

	m_Attachments[m_DepthAttachmentIndex] = RenderPassDepthAttachment();
	m_Attachments[m_DepthAttachmentIndex].texture = m_OffscreenDepthBuffer;

	m_bAttachmentsCreated = true;
}

void ForwardRenderer::createRenderPass(RenderBackend& renderBackend)
{
	ENGINE_ASSERT(m_bAttachmentsCreated);
	m_RenderPassDesc.colorFormats = { m_ColorFormat };
	m_RenderPassDesc.depthStencilFormat = m_DepthFormat;

	m_bRenderPassCreated = true;
}

void ForwardRenderer::createShaders(RenderBackend& renderBackend)
{
	m_VertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "Default.vert.hlsl" };
	
	renderBackend.createShader(m_VertexShader);
	m_FragmentShader.desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT, .shaderFilename = "Default.frag.hlsl" };

	renderBackend.createShader(m_FragmentShader);
	m_bShadersCreated = true;
}

void ForwardRenderer::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts)
{
	ENGINE_ASSERT(m_bShadersCreated);

	m_GraphicsPipeline.debugName = "Forward Renderer Pipeline";
	m_GraphicsPipeline.desc.vertexInputState.vertexBindings = std::span(Vertex_PosNormalTexCoord::bindings);
	m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = std::span(Vertex_PosNormalTexCoord::attributes);
	m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.descriptorSetLayouts = descriptorSetLayouts;

	renderBackend.createGraphicsPipeline(m_GraphicsPipeline, m_RenderPassDesc);

	m_bGraphicsPipelineCreated = true;
}
