#include "FileUtils.hpp"

#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>

std::string FileUtils::readText(std::string filename)
{
    return read(filename, "r");
}

std::string FileUtils::readBinary(std::string filename)
{
    return read(filename, "rb");
}

json FileUtils::parseJson(const char* pathToJsonFile)
{
    std::ifstream conf(pathToJsonFile);

    json data;

    if (!conf.is_open())
    {
        LOG_ERROR("Failed to open {}", pathToJsonFile);
    }
    else
    {
        data = json::parse(conf);
    }

    return data;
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
        std::string error = "File open failed : " + filename + " " + errmsg;
        LOG_ERROR("{}", error.c_str());
    }

    return buffer;
}
