#pragma once

#include <iostream>
#include <vector>

class Image
{
public:
	unsigned char* getDataPtr() { return data.data(); }
	size_t getSizeBytes() { return width * height  * 4 * sizeof(unsigned char); }
	int width, height; // channels = # 8-bit components per pixel
	const int channels = 4;

	friend class FileUtils;
protected:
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

