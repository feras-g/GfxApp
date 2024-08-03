#pragma once

#include <Core/Graphics/Components/ResourceHandle.h>
#include <Core/Graphics/GraphicsResources.hpp>

#include <vector>

class TextureManager
{
public:
	TextureManager() = default;

	/*
	 *	param[in] filepath Path to image file
	 * 
	 *  return Handle to texture resource
	 */
	TextureHandle loadFromFile(const char* filepath);

protected:
	std::vector<Texture> m_textures;

	TextureManager(const TextureManager& other) = delete;
	TextureManager(TextureManager&& other) = delete;
	TextureManager& operator=(const TextureManager& other) = delete;
	TextureManager& operator=(TextureManager&& other) = delete;
};