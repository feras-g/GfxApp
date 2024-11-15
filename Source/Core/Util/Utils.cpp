#include "Utils.h"

namespace GenericUtils
{
    std::string GenericUtils::getWorkingDirectoryPath()
    {
        return std::filesystem::current_path().generic_string();
    }
}

