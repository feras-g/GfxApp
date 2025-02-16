#pragma once

#include <fstream>
#include <iostream>
#include <vector>

#include <ThirdParty/nlohmann/json.hpp>
using json = nlohmann::json;

class FileUtils
{
public:
	static std::string readText(std::string filename);
	static std::string readBinary(std::string filename);
	static json parseJson(const char* pathToJsonFile);

protected:
	static std::string read(std::string filename, std::string mode);
};

