#pragma once

#include <iostream>
#include <vector>

struct Image
{
	const int channels = 4;
	int width, height; // channels = # 8-bit components per pixel
	size_t getSizeBytes() { return width * height  * 4 * sizeof(unsigned char); }
	unsigned char* getDataPtr() { return data.data(); }
	std::vector<unsigned char> data;
};

class FileUtils
{
public:
	static std::string readText(std::string filename);
	static std::string readBinary(std::string filename);
	static void loadImage(Image& image, std::string filename);

protected:
	static std::string read(std::string filename, std::string mode);
};

