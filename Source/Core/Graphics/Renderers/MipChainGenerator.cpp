#include "MipChainGenerator.hpp"

#include <Core/Graphics/Components/RenderBackend.h>

const unsigned int WorkGroupSizeX = 16;
const unsigned int WorkGroupSizeY = 16;

void MipChainGenerator::generate(RenderBackend& renderBackend, Texture& texture)
{
	static bool m_bIsShaderCreated = false;
	static bool m_bIsPipelineCreated = false;
	static bool m_bIsDescriptorSetCreated = false;

	if (not m_bIsShaderCreated)
	{
		m_ComputeShader.desc.stage = ShaderStage::SHADER_STAGE_COMPUTE;
		m_ComputeShader.desc.shaderFilename = "GenerateMipChain.comp.hlsl";
		renderBackend.createShader(m_ComputeShader);
		m_bIsShaderCreated = true;
	}

	/* Create a descriptor set containing a descriptor array of image views to each mip level */
	DescriptorBinding binding[1];
	binding[0].debugName = "Mip levels descriptor array";
	binding[0].bindingNumber = 0;
	binding[0].descriptorCount = texture.desc.mipLevels;
	binding[0].descriptorType = DescriptorType::STORAGE_IMAGE;
	binding[0].shaderStages = ShaderStage::SHADER_STAGE_COMPUTE;

	for (int mipLevel = 0; mipLevel < texture.desc.mipLevels; mipLevel++)
	{
		binding[0].imageDescriptorData.push_back({ texture.gfxApiResourceHandle, ImageLayout::GENERAL, mipLevel });
	}

	if (not m_bIsDescriptorSetCreated)
	{
		m_DescriptorSet.desc.layout.bindings.push_back(binding[0]);
		renderBackend.createDescriptorSet(m_DescriptorSet);
		m_bIsDescriptorSetCreated = true;
	}
	else
	{
		renderBackend.updateDescriptorSet(m_DescriptorSet, binding);
	}

	/* Compute pipeline */
	if (not m_bIsPipelineCreated)
	{
		m_ComputePipeline.debugName = "MipChain Generator";
		m_ComputePipeline.desc.CS = m_ComputeShader.gfxApiResourceHandle;
		m_ComputePipeline.desc.pushConstantRanges.push_back({ 0, sizeof(m_PushConstants), ShaderStage::SHADER_STAGE_COMPUTE });
		m_bIsPipelineCreated = true;
	}
	m_ComputePipeline.desc.descriptorSetLayouts = { m_DescriptorSet.desc.layout };
	renderBackend.createComputePipeline(m_ComputePipeline);

	unsigned int dstTexWidth = texture.desc.width / 2;
	unsigned int dstTexHeight = texture.desc.height / 2;

	CommandBuffer cmdBuffer;
	renderBackend.beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
	for (unsigned int i = 1; i < texture.desc.mipLevels; i++)
	{
		m_PushConstants.srcMipIndex = i - 1;
		m_PushConstants.dstMipIndex = i;

		const unsigned int WorkGroupCountX = std::max(1u, dstTexWidth / WorkGroupSizeX);
		const unsigned int WorkGroupCountY = std::max(1u, dstTexHeight / WorkGroupSizeY);

#ifdef ENGINE_DEBUG_BUILD
		LOG_INFO("WorkGroupCountX : {} | WorkGroupCountY : {}", WorkGroupCountX, WorkGroupCountY);
#endif // ENGINE_DEBUG_BUILD
		renderBackend.bindDescriptorSet(cmdBuffer, 0, m_ComputePipeline, m_DescriptorSet);
		renderBackend.bindPipeline(cmdBuffer, m_ComputePipeline);
		renderBackend.pushConstants(cmdBuffer, m_ComputePipeline, ShaderStage::SHADER_STAGE_COMPUTE, 0, sizeof(m_PushConstants), &m_PushConstants);
		renderBackend.dispatch(cmdBuffer, WorkGroupCountX, WorkGroupCountY, 1);
		renderBackend.addExecutionDependency(cmdBuffer, PipelineStage::COMPUTE_SHADER, PipelineStage::COMPUTE_SHADER);

		dstTexWidth /= 2;
		dstTexHeight /= 2;
	}
	renderBackend.submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
}
