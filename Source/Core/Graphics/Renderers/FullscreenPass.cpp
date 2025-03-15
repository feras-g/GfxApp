#include "FullscreenPass.h"

void FullscreenQuadRenderer::init(RenderBackend& renderBackend, const CommonRenderResources& commonRenderResources, std::string_view fragmentShaderFilename, std::span<DescriptorSet> fragmentShaderDescriptorSets)
{
	m_ViewportDesc.width = m_ScissorDesc.width = renderBackend.swapchain->desc.width;
	m_ViewportDesc.height = m_ScissorDesc.height = renderBackend.swapchain->desc.height;
	
	renderPassDesc.colorFormats = { commonRenderResources.offscreenColorAttachment.getFormat() };

	/* Default descriptor set */
	DescriptorSet& descriptorSet = descriptorSets.emplace_back(DescriptorSet());
	descriptorSet.addImageDescriptorBinding(DescriptorType::COMBINED_IMAGE_SAMPLER, ShaderStage::SHADER_STAGE_FRAGMENT, 1, 
		{{ 
			commonRenderResources.offscreenColorAttachment.texture.gfxApiResourceHandle, 
			ImageLayout::SHADER_READ_ONLY, 
			-1, 
			renderBackend.GetSampler(SamplerType::CLAMP_NEAREST)
		}});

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
	renderBackend.bindPipeline(cmdBuffer, graphicsPipeline);
	renderBackend.bindDescriptorSet(cmdBuffer, 0, graphicsPipeline, descriptorSets[0]);
	renderBackend.draw(3, 0, 1, 0);
}

void FullscreenQuadRenderer::createShaders(RenderBackend& renderBackend, std::string_view fragmentShaderFilename)
{
	m_FragmentShader.desc.shaderFilename = fragmentShaderFilename.data();
	m_FragmentShader.desc.stage = ShaderStage::SHADER_STAGE_FRAGMENT;
	renderBackend.createShader(m_FragmentShader);

	m_VertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "TriangleFullscreen.vert.hlsl" };
	renderBackend.createShader(m_VertexShader);
}

void FullscreenQuadRenderer::createGraphicsPipeline(RenderBackend& renderBackend)
{
	graphicsPipeline.debugName = "Fullscreen Renderer Pipeline";
	graphicsPipeline.desc.vertexInputState.vertexBindings = {};
	graphicsPipeline.desc.vertexInputState.vertexAttributes = {};
	graphicsPipeline.desc.VS = m_VertexShader.gfxApiResourceHandle;
	graphicsPipeline.desc.FS = m_FragmentShader.gfxApiResourceHandle;
	for (const DescriptorSet& set : descriptorSets)
	{
		graphicsPipeline.desc.descriptorSetLayouts.push_back(set.layout);
	}
	renderBackend.createGraphicsPipeline(graphicsPipeline, renderPassDesc);
}
