#include "FullscreenPass.h"

void FullscreenQuadRenderer::init(RenderBackend& renderBackend, const RenderPassAttachment& colorAttachment, std::string_view fragmentShaderFilename, std::span<DescriptorSet> fragmentShaderDescriptorSets)
{
	m_ViewportDesc.width = m_ScissorDesc.width = renderBackend.getSwapchainWidth();
	m_ViewportDesc.height = m_ScissorDesc.height = renderBackend.getSwapchainHeight();
	m_ColorAttachment = colorAttachment;
	m_RenderPassDesc.colorFormats = { m_ColorAttachment.getFormat() };

	/* Default descriptor set */
	DescriptorSet& descriptorSet = descriptorSets.emplace_back(DescriptorSet());
	descriptorSet.desc.layout.bindings.push_back(
		{
			.debugName = "Descriptor Binding : Renderer Common Final render output",
			.bindingNumber = 0,
			.descriptorCount = 1,
			.descriptorType = DescriptorType::COMBINED_IMAGE_SAMPLER,
			.shaderStages = ShaderStage::SHADER_STAGE_FRAGMENT,
			.imageDescriptorData
			{
				{ m_ColorAttachment.texture.gfxApiResourceHandle, ImageLayout::SHADER_READ_ONLY }
			}
		});
	renderBackend.createDescriptorSet(descriptorSet);

	for (DescriptorSet& set : fragmentShaderDescriptorSets)
	{
		descriptorSets.push_back(set);
	}

	createShaders(renderBackend, fragmentShaderFilename);
	createGraphicsPipeline(renderBackend);
}

void FullscreenQuadRenderer::render(RenderBackend& renderBackend, CommandBuffer& cmdBuffer)
{
	renderBackend.bindPipeline(cmdBuffer, m_GraphicsPipeline);
	renderBackend.bindDescriptorSet(cmdBuffer, 0, m_GraphicsPipeline, descriptorSets[0]);
	renderBackend.draw(3, 0, 1, 0);
}

void FullscreenQuadRenderer::createShaders(RenderBackend& renderBackend, std::string_view fragmentShaderFilename)
{
	m_FragmentShader.desc.shaderFilename = fragmentShaderFilename.data();
	m_FragmentShader.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
	renderBackend.createShader(m_FragmentShader);

	m_VertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "FullscreenTriangle.vert.hlsl" };
	renderBackend.createShader(m_VertexShader);
}

void FullscreenQuadRenderer::createGraphicsPipeline(RenderBackend& renderBackend)
{
	m_GraphicsPipeline.debugName = "Fullscreen Renderer Pipeline";
	m_GraphicsPipeline.desc.vertexInputState.vertexBindings = {};
	m_GraphicsPipeline.desc.vertexInputState.vertexAttributes = {};
	m_GraphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
	m_GraphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	for (const DescriptorSet& set : descriptorSets)
	{
		m_GraphicsPipeline.desc.descriptorSetLayouts.push_back(set.desc.layout);
	}
	renderBackend.createGraphicsPipeline(m_GraphicsPipeline, m_RenderPassDesc);
	m_bGraphicsPipelineCreated = true;
}
