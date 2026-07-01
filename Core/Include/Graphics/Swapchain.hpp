#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_SWAPCHAIN_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_SWAPCHAIN_HPP

#include <vector>
#include <Graphics/Texture.hpp>
#include <Graphics/GraphicsEnums.hpp>

struct SwapchainDesc
{
	uint32_t width = 1;
	uint32_t height = 1;
	uint32_t imageCount = 2;
	Format format = Format::R8G8B8A8_SRGB;
	ColorSpace colorSpace = ColorSpace::SRGB_NON_LINEAR;
};

struct Swapchain : GraphicsResource
{
	SwapchainDesc desc;
	std::vector<Texture> textures; /* One for each color buffer */
	uint32_t currentImageIndex = 0; /* The currently acquired swapchain index set by the graphics API */
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_SWAPCHAIN_HPP
