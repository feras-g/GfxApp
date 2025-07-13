#pragma once

/* Generates a mipchain for a given texture */

#include <Core/Graphics/Shader.hpp>
#include <Core/Graphics/Pipeline.hpp>

class RenderBackend;
class Texture;

class MipChainGenerator
{
public:
	static void Generate(RenderBackend& renderBackend, Texture& texture);
protected:

	struct PushConstant
	{
		int srcMipIndex = 0;
		int dstMipIndex = 0;
	};

	static inline PushConstant m_PushConstants;
};