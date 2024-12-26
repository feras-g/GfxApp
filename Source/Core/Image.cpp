#include "Image.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

void Image::loadFromFile(std::string filename)
{
    unsigned char* imdata = stbi_load(filename.c_str(), &imageInfo.width, &imageInfo.height, nullptr, 4);

    assert(imdata);
    /* Force using RGBA */
    imageInfo.channels = 4;

    if (nullptr != imdata)
    {
        size_t sizeBytes = imageInfo.width * imageInfo.height * imageInfo.channels * sizeof(unsigned char);
        data.resize(sizeBytes);
        memcpy(data.data(), imdata, sizeBytes);
        stbi_image_free(imdata);
    }
}

void Image::loadFromMemory(unsigned char* buffer, size_t bufferSizeBytes)
{
    unsigned char* imdata = stbi_load_from_memory(buffer, bufferSizeBytes, &imageInfo.width, &imageInfo.height, nullptr, 4);

    assert(imdata);
    /* Force using RGBA */
    imageInfo.channels = 4;

    if (nullptr != imdata)
    {
        size_t imageSizeBytes = imageInfo.width * imageInfo.height * imageInfo.channels * sizeof(unsigned char);
        data.resize(imageSizeBytes);
        memcpy(data.data(), imdata, imageSizeBytes);
        stbi_image_free(imdata);
    }
}


void Image::getImageInfo(std::string filename, ImageInfo& imageInfo)
{
    stbi_info(filename.c_str(), &imageInfo.width, &imageInfo.height, &imageInfo.channels);
}