#include "FullscreenPass.h"

void FullscreenPass::init(RenderBackend& renderBackend, Shader& fragmentShader, std::span<DescriptorSetLayout> descriptorSetLayouts, uint32_t renderWidth, uint32_t renderHeight)
{
	m_FragmentShader = fragmentShader;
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

void FullscreenPass::beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	m_bRenderPassStarted = true;

	renderBackend.addImageMemoryBarrier(cmdBuffer, m_OffscreenColorBuffer, ImageLayout::COLOR_ATTACHMENT);

	renderBackend.setViewports(1, &m_ViewportDesc);
	renderBackend.setScissors(1, &m_ScissorDesc);
	renderBackend.beginRenderPass(std::span(m_Attachments));

	/* Fullscreen triangle is drawn from vertex shader */
	renderBackend.draw(3, 0, 1, 0);
}

void FullscreenPass::endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer)
{
	ENGINE_ASSERT(m_bInitSuccess);
	if (m_bRenderPassStarted)
	{
		renderBackend.endRenderPass();
		renderBackend.addImageMemoryBarrier(cmdBuffer, m_OffscreenColorBuffer, ImageLayout::SHADER_READ_ONLY);
		m_bRenderPassStarted = false;
	}

}

void FullscreenPass::displayUI()
{
	EngineImGui::beginWindow("Fullscreen Pass");
	EngineImGui::image(m_OffscreenColorBuffer, "Fullscreen Pass Output");
	EngineImGui::endWindow();
}

void FullscreenPass::destroy()
{
}

void FullscreenPass::bindPipeline(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const
{
	renderBackend.bindPipeline(cmdBuffer, m_GraphicsPipeline);
}

void FullscreenPass::createAttachments(RenderBackend& renderBackend)
{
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
	renderBackend.createTexture(m_OffscreenColorBuffer, nullptr, 0, false);
	m_Attachments[m_ColorAttachmentIndex] = RenderPassColorAttachment();
	m_Attachments[m_ColorAttachmentIndex].texture = m_OffscreenColorBuffer;

	m_bAttachmentsCreated = true;
}

void FullscreenPass::createRenderPass(RenderBackend& renderBackend)
{
	ENGINE_ASSERT(m_bAttachmentsCreated);
	m_RenderPassDesc.colorFormats = { m_ColorFormat };
	m_bRenderPassCreated = true;
}

void FullscreenPass::createShaders(RenderBackend& renderBackend)
{
	m_VertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "FullscreenTriangle.vert.hlsl" };
	renderBackend.createShader(m_VertexShader);
	m_bShadersCreated = true;
}

void FullscreenPass::createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts)
{
	ENGINE_ASSERT(m_bShadersCreated);

	m_GraphicsPipeline.debugName = "Fullscreen Renderer Pipeline";
	m_GraphicsPipeline.desc.vertexInputState.vertexBindings = {};
	m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = {};
	m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.descriptorSetLayouts.assign(descriptorSetLayouts.begin(), descriptorSetLayouts.end());
	renderBackend.createGraphicsPipeline(m_GraphicsPipeline, m_RenderPassDesc);

	m_bGraphicsPipelineCreated = true;
}
