#pragma once

/* Generate a mipchain for a given texture */

#include <Core/Graphics/GraphicsResources.hpp>

class RenderBackend;

class MipChainGenerator
{
public:
	static void generate(RenderBackend& renderBackend, Texture& texture);
protected:


	static inline bool m_bIsShaderCreated = false;
	static inline bool m_bIsPipelineCreated = false;
	static inline bool m_bIsDescriptorSetCreated = false;
	static inline Shader m_ComputeShader;
	static inline ComputePipeline m_ComputePipeline;
	static inline DescriptorSet m_DescriptorSet;

	struct PushConstant
	{
		int srcMipIndex = 0;
		int dstMipIndex = 0;
	};

	static inline PushConstant m_PushConstants;
};