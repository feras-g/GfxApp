#include "Utils.h"


namespace GenericUtils
{
    std::string GenericUtils::getCurrentPath()
    {
        return std::filesystem::current_path().generic_string();
    }
}

