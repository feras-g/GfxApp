#pragma once

#include <vector>
#include <Core/Graphics/Texture.hpp>
#include <Core/Graphics/GraphicsEnums.hpp>

struct SwapchainDesc
{
	uint32_t width = 1;
	uint32_t height = 1;
	uint32_t imageCount = 2;
	Format format = Format::R8G8B8A8_SRGB;
	ColorSpace colorSpace = ColorSpace::SRGB_NON_LINEAR;
};

struct Swapchain : GraphicsApiResource
{
	SwapchainDesc desc;
	std::vector<Texture> textures; /* One for each color buffer */
	uint32_t currentImageIndex = 0; /* The currently acquired swapchain index set by the graphics API */
};