#include "MipChainGenerator.hpp"

#include <Core/Graphics/Components/RenderBackend.h>

#include <unordered_map>

const unsigned int WorkGroupSizeX = 16;
const unsigned int WorkGroupSizeY = 16;

void MipChainGenerator::generate(RenderBackend& renderBackend, Texture& texture)
{
	static bool m_bIsShaderCreated = false;
	static bool m_bIsPipelineCreated = false;
	static bool m_bIsDescriptorSetCreated = false;

	/* Allows reusing a descriptor set for a given number of mip-maps to generate */
	static std::unordered_map<size_t, DescriptorSet> mipCountToDescriptorSet;

	if (not m_bIsShaderCreated)
	{
		m_ComputeShader.debugName = "GenerateMipChain.comp.hlsl";
		m_ComputeShader.desc.stage = ShaderStage::SHADER_STAGE_COMPUTE;
		m_ComputeShader.desc.shaderFilename = "GenerateMipChain.comp.hlsl";
		renderBackend.createShader(m_ComputeShader);
		m_bIsShaderCreated = true;
	}

	/* Create or update descriptor set holding descriptor array with each mip level */
	auto search = mipCountToDescriptorSet.find(texture.desc.mipLevels);
	if (search == mipCountToDescriptorSet.end())
	{
		mipCountToDescriptorSet.insert({ texture.desc.mipLevels, DescriptorSet() });

		std::vector<ImageDescriptor> mipDescriptors(texture.desc.mipLevels);
		for (int mipLevel = 0; mipLevel < texture.desc.mipLevels; mipLevel++)
		{
			mipDescriptors[mipLevel] = { texture.gfxApiResourceHandle, ImageLayout::GENERAL, mipLevel };
		}

		mipCountToDescriptorSet[texture.desc.mipLevels].addImageDescriptorBinding(DescriptorType::STORAGE_IMAGE, ShaderStage::SHADER_STAGE_COMPUTE, texture.desc.mipLevels, mipDescriptors);
		mipCountToDescriptorSet[texture.desc.mipLevels].debugName = (std::string("Descriptor Set Mipchain Generator MipLevel") + std::to_string(texture.desc.mipLevels)).c_str();
		renderBackend.createDescriptorSet(mipCountToDescriptorSet[texture.desc.mipLevels]);
	}
	else
	{
		std::vector<ImageDescriptor> mipDescriptors(texture.desc.mipLevels);
		for (int mipLevel = 0; mipLevel < texture.desc.mipLevels; mipLevel++)
		{
			mipDescriptors[mipLevel] = { texture.gfxApiResourceHandle, ImageLayout::GENERAL, mipLevel };
		}

		mipCountToDescriptorSet[texture.desc.mipLevels].writeDescriptorBindingData(0, mipDescriptors);
		
		renderBackend.updateDescriptorSet(mipCountToDescriptorSet[texture.desc.mipLevels]);
	}

	/* Compute pipeline */
	if (not m_bIsPipelineCreated)
	{
		m_ComputePipeline.debugName = "MipChain Generator";
		m_ComputePipeline.desc.CS = m_ComputeShader.gfxApiResourceHandle;
		m_ComputePipeline.desc.pushConstantRanges.push_back({ 0, sizeof(m_PushConstants), ShaderStage::SHADER_STAGE_COMPUTE });
		m_bIsPipelineCreated = true;
	}
	m_ComputePipeline.desc.descriptorSetLayouts = { mipCountToDescriptorSet[texture.desc.mipLevels].getLayout() };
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
		renderBackend.bindDescriptorSet(cmdBuffer, 0, m_ComputePipeline, mipCountToDescriptorSet[texture.desc.mipLevels]);
		renderBackend.bindPipeline(cmdBuffer, m_ComputePipeline);
		renderBackend.pushConstants(cmdBuffer, m_ComputePipeline, ShaderStage::SHADER_STAGE_COMPUTE, 0, sizeof(m_PushConstants), &m_PushConstants);
		renderBackend.dispatch(cmdBuffer, WorkGroupCountX, WorkGroupCountY, 1);
		renderBackend.addExecutionDependency(cmdBuffer, PipelineStage::COMPUTE_SHADER, PipelineStage::COMPUTE_SHADER);

		dstTexWidth /= 2;
		dstTexHeight /= 2;
	}
	renderBackend.submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
}
