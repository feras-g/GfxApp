#include "Image.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "Util/Logger.h"

void Image::SetData(unsigned char* imdata)
{
    assert(imdata);

    if (nullptr != imdata)
    {
        data.resize(imageInfo.width * imageInfo.height * imageInfo.channels * sizeof(unsigned char));
        memcpy(data.data(), imdata, data.size());
    }
}

void Image::LoadFromFile(std::string filename)
{
    stbi_info(filename.c_str(), &imageInfo.width, &imageInfo.height, &imageInfo.channels);
    
    int req_comp = 0;

    if (imageInfo.channels == 3)
    {
        req_comp = 4;
        imageInfo.channels = 4;
    }

    unsigned char* imdata = stbi_load(filename.c_str(), &imageInfo.width, &imageInfo.height, nullptr, req_comp);
    SetData(imdata);
    free(imdata);
}

void Image::LoadFromMemory(unsigned char* buffer, size_t bufferSizeBytes)
{
    stbi_info_from_memory(buffer, bufferSizeBytes, &imageInfo.width, &imageInfo.height, &imageInfo.channels);
    int req_comp = 0;

    if (imageInfo.channels == 3)
    {
        req_comp = 4;
        imageInfo.channels = 4;
    }

    unsigned char* imdata = stbi_load_from_memory(buffer, bufferSizeBytes, &imageInfo.width, &imageInfo.height, nullptr, req_comp);
    SetData(imdata);
    free(imdata);
}