#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_TEXTURE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_TEXTURE_HPP

#include <numeric>

#include <Graphics/GraphicsResource.hpp>
#include <Graphics/GraphicsEnums.hpp>
#include <Graphics/Sampler.hpp>

struct TextureDesc
{
	uint32_t width = 1;
	uint32_t height = 1;
	uint32_t depth = 1;
	uint32_t arrayLayers = 1;
	uint32_t mipLevels = 1;
	uint32_t sampleCount = 1;
	Format   format = Format::NONE;
	ImageLayout imageLayout = ImageLayout::UNDEFINED;
	ImageAspect imageAspect = ImageAspect::ASPECT_NONE;
	ImageType imageType = ImageType::TEXTURE_2D;
	ImageUsage imageUsage = USAGE_NONE;
};

struct Texture : GraphicsResource
{
	TextureDesc desc;
	Sampler sampler; // optional
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_TEXTURE_HPP
