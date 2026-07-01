#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_MIPCHAINGENERATOR_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_MIPCHAINGENERATOR_HPP

/* Generates a mipchain for a given texture */

class RenderBackend;
struct Texture;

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

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_MIPCHAINGENERATOR_HPP
