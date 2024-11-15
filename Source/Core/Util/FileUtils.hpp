#pragma once

#include <iostream>
#include <vector>

class FileUtils
{
public:
	static std::string readText(std::string filename);
	static std::string readBinary(std::string filename);

protected:
	static std::string read(std::string filename, std::string mode);
};

