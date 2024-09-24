#include "FileUtils.hpp"

#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

std::string FileUtils::readText(std::string filename)
{
    return read(filename, "r");
}

std::string FileUtils::readBinary(std::string filename)
{
    return read(filename, "rb");
}

void FileUtils::loadImage(Image& image, std::string filename)
{
    unsigned char* data = stbi_load(filename.c_str(), &image.width, &image.height, nullptr, 4);

    if (nullptr != data)
    {
        size_t sizeBytes = image.width * image.height * image.channels * sizeof(unsigned char);
        image.data.resize(sizeBytes);
        memcpy(image.data.data(), data, sizeBytes);
        stbi_image_free(data);
    }
}

std::string FileUtils::read(std::string filename, std::string mode)
{
    FILE* fp = nullptr;
    errno_t err = fopen_s(&fp, filename.c_str(), mode.c_str());
    std::string buffer;

    if (fp && err == 0)
    {
        fseek(fp, 0, SEEK_END);
        long sizeBytes = ftell(fp);
        rewind(fp);
        buffer.resize(sizeBytes);
        fread(buffer.data(), 1, sizeBytes, fp);
        fclose(fp);
    }
    else
    {
        constexpr size_t errnoMsgMaxLen = 256;
        char errmsg[errnoMsgMaxLen];
        strerror_s(errmsg, errnoMsgMaxLen, err);
        std::string error = "File open failed : " + filename + errmsg;
        LOG_ERROR("{}", error.c_str());
        ENGINE_ASSERT_MSG(false, error.c_str());
    }

    return buffer;
}
