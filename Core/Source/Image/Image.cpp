#include "Image/Image.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"

#include "Utils/Logger.hpp"
#include <cstdint>

void Image::LoadFromFile(const std::string& filename)
{
    // Reset image state
    imageInfo.width = 0;
    imageInfo.height = 0;
    imageInfo.channels = 0;
    m_Data.clear();

    // Query image info
    int ok = stbi_info(filename.c_str(), &imageInfo.width, &imageInfo.height, &imageInfo.channels);
    if (not ok)
    {
        LOG_ERROR("Image::LoadFromFile failed to query info for: {}", filename);
        return;
    }

    // Always request RGBA (4 channels)
    const int req_comp = 4;
    imageInfo.channels = 4;

    uint8_t* imdata = static_cast<uint8_t*>(stbi_load(filename.c_str(), &imageInfo.width, &imageInfo.height, nullptr, req_comp));
    if (imdata == nullptr)
    {
        LOG_ERROR("Image::LoadFromFile failed to load: {}", filename);
        imageInfo.width = 0;
        imageInfo.height = 0;
        imageInfo.channels = 0;
        return;
    }

    m_Data.resize(imageInfo.width * imageInfo.height * imageInfo.channels);
    memcpy(m_Data.data(), imdata, m_Data.size());
    stbi_image_free(imdata);
}

void Image::LoadFromMemory(const uint8_t* buffer, size_t bufferSizeBytes)
{
    // Reset image state
    imageInfo.width = 0;
    imageInfo.height = 0;
    imageInfo.channels = 0;
    m_Data.clear();

    if (buffer == nullptr || bufferSizeBytes == 0)
    {
        LOG_ERROR("Image::LoadFromMemory received null or empty buffer");
        return;
    }

    // Validate buffer size fits in int
    if (bufferSizeBytes > INT_MAX)
    {
        LOG_ERROR("Image::LoadFromMemory buffer size exceeds INT_MAX");
        return;
    }

    // Query image info
    int ok = stbi_info_from_memory(buffer, static_cast<int>(bufferSizeBytes), &imageInfo.width, &imageInfo.height, &imageInfo.channels);
    if (not ok)
    {
        LOG_ERROR("Image::LoadFromMemory failed to query image info");
        return;
    }

    // Always request RGBA (4 channels) for consistency
    const int req_comp = 4;
    imageInfo.channels = 4;

    uint8_t* imdata = static_cast<uint8_t*>(stbi_load_from_memory(buffer, static_cast<int>(bufferSizeBytes), &imageInfo.width, &imageInfo.height, nullptr, req_comp));
    if (imdata == nullptr)
    {
        LOG_ERROR("Image::LoadFromMemory failed to load image data");
        imageInfo.width = 0;
        imageInfo.height = 0;
        imageInfo.channels = 0;
        return;
    }

    m_Data.resize(imageInfo.width * imageInfo.height * imageInfo.channels);
    memcpy(m_Data.data(), imdata, m_Data.size());
    stbi_image_free(imdata);
}