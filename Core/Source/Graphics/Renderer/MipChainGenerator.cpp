#include "Graphics/Renderer/MipChainGenerator.hpp"

#include <Graphics/Shader.hpp>
#include <Graphics/Pipeline.hpp>
#include "Graphics/RenderBackend/RenderBackend.hpp"
#include "Graphics/CommandBuffer.hpp"

#include <unordered_map>

const unsigned int BlockDimX = 16;
const unsigned int BlockDimY = 16;

void MipChainGenerator::Generate(RenderBackend& renderBackend, Texture& texture)
{
	static bool m_bIsShaderCreated = false;
	static bool m_bIsPipelineCreated = false;
	static bool m_bIsDescriptorSetCreated = false;

	static Shader computeShader;
	static ComputePipeline computePipeline;

	/* Allows reusing a descriptor set for a given number of mip-maps to generate */
	static std::unordered_map<size_t, DescriptorSet> mipCountToDescriptorSet;

	if (not m_bIsShaderCreated)
	{
		computeShader.debugName = "GenerateMipChain.comp.hlsl";
		computeShader.desc.stage = ShaderStage::SHADER_STAGE_COMPUTE;
		computeShader.desc.shaderFilename = "GenerateMipChain.comp.hlsl";
		renderBackend.CreateShader(computeShader);
		m_bIsShaderCreated = true;
	}

	/* Create the descriptor set holding a texture descriptor array of mip levels */
	bool isNotFound = mipCountToDescriptorSet.find(texture.desc.mipLevels) == mipCountToDescriptorSet.end();
	if (isNotFound)
	{
		mipCountToDescriptorSet.insert({ texture.desc.mipLevels, DescriptorSet() });

		std::vector<ImageDescriptor> mipDescriptors(texture.desc.mipLevels);
		for (uint32_t mipLevel = 0; mipLevel < texture.desc.mipLevels; mipLevel++)
		{
			mipDescriptors[mipLevel] = { texture.GetGfxApiResourceHandle(), ImageLayout::GENERAL, (int)mipLevel};
		}

		mipCountToDescriptorSet[texture.desc.mipLevels].addImageDescriptorBinding(DescriptorType::STORAGE_IMAGE, ShaderStage::SHADER_STAGE_COMPUTE, texture.desc.mipLevels, mipDescriptors);
		mipCountToDescriptorSet[texture.desc.mipLevels].debugName = (std::string("Descriptor Set Mipchain Generator MipLevel") + std::to_string(texture.desc.mipLevels)).c_str();
		renderBackend.CreateDescriptorSet(mipCountToDescriptorSet[texture.desc.mipLevels]);
	}
	else
	{
		std::vector<ImageDescriptor> mipDescriptors(texture.desc.mipLevels);
		for (uint32_t mipLevel = 0; mipLevel < texture.desc.mipLevels; mipLevel++)
		{
			mipDescriptors[mipLevel] = { texture.GetGfxApiResourceHandle(), ImageLayout::GENERAL, (int)mipLevel};
		}

		mipCountToDescriptorSet[texture.desc.mipLevels].WriteDescriptorBindingData(0, mipDescriptors);
	}

	renderBackend.UpdateDescriptorSet(mipCountToDescriptorSet[texture.desc.mipLevels]);

	/* Compute pipeline */
	if (not m_bIsPipelineCreated)
	{
		computePipeline.debugName = "MipChain Generator Pipeline";
		computePipeline.desc.CS = computeShader.GetGfxApiResourceHandle();
		computePipeline.desc.pushConstantRanges.push_back({ 0, sizeof(m_PushConstants), ShaderStage::SHADER_STAGE_COMPUTE });
		m_bIsPipelineCreated = true;
	}
	computePipeline.desc.descriptorSetLayouts = { mipCountToDescriptorSet[texture.desc.mipLevels].GetLayout() };
	renderBackend.CreateComputePipeline(computePipeline);

	unsigned int dstTexWidth = std::max(1u, texture.desc.width / 2);
	unsigned int dstTexHeight = std::max(1u, texture.desc.height / 2);

	CommandBuffer cmdBuffer;
	renderBackend.BeginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
	renderBackend.BindDescriptorSet(cmdBuffer, 0, computePipeline, mipCountToDescriptorSet[texture.desc.mipLevels]);
	renderBackend.BindPipeline(cmdBuffer, computePipeline);

	for (unsigned int i = 1; i < texture.desc.mipLevels; i++)
	{
		m_PushConstants.srcMipIndex = i - 1;
		m_PushConstants.dstMipIndex = i;
		m_PushConstants.srcWidth = dstTexWidth * 2;
		m_PushConstants.srcHeight = dstTexHeight * 2;

		renderBackend.PushConstants(cmdBuffer, computePipeline, ShaderStage::SHADER_STAGE_COMPUTE, 0, sizeof(m_PushConstants), &m_PushConstants);

		const unsigned int gridSizeX = std::max(1u, dstTexWidth / BlockDimX);
		const unsigned int gridSizeY = std::max(1u, dstTexHeight / BlockDimY);

#ifdef ENGINE_DEBUG_BUILD 
		//LOG_INFO("GridSizeXY : {},{} | SrcDstMip : {}->{} | DstSize {}x{}", gridSizeX, gridSizeY, m_PushConstants.srcMipIndex, m_PushConstants.dstMipIndex, dstTexWidth, dstTexHeight);
#endif // ENGINE_DEBUG_BUILD
		renderBackend.Dispatch(cmdBuffer, gridSizeX, gridSizeY, 1);
		renderBackend.AddExecutionDependency(cmdBuffer, PipelineStage::COMPUTE_SHADER, PipelineStage::COMPUTE_SHADER);

		dstTexWidth = std::max(1u, dstTexWidth / 2);
		dstTexHeight = std::max(1u, dstTexHeight / 2);
	}
	renderBackend.submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
}
