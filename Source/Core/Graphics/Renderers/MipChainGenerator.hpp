#pragma once

/* Generates a mipchain for a given texture */

#include <Core/Graphics/GraphicsResources.hpp>

class RenderBackend;

class MipChainGenerator
{
public:
	static void generate(RenderBackend& renderBackend, Texture& texture);
protected:

	static inline Shader m_ComputeShader;
	static inline ComputePipeline m_ComputePipeline;

	struct PushConstant
	{
		int srcMipIndex = 0;
		int dstMipIndex = 0;
	};

	static inline PushConstant m_PushConstants;
};