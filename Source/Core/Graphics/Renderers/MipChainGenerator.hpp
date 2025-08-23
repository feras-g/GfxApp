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
		unsigned int srcMipIndex = 0;
		unsigned int dstMipIndex = 0;
		unsigned int srcWidth = 0;
		unsigned int srcHeight = 0;
	};

	static inline PushConstant m_PushConstants;
};