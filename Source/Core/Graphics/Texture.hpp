#pragma once

#include <numeric>

#include <Core/Graphics/GraphicsApiResource.hpp>
#include <Core/Graphics/GraphicsEnums.hpp>
#include <Core/Graphics/Sampler.hpp>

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

struct Texture : GraphicsApiResource
{
	TextureDesc desc;
	Sampler sampler; // optional
};