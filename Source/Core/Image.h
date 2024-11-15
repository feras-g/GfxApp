#pragma once

#include <vector>
#include <string>

struct ImageInfo
{
	int width;
	int height;
	int channels;
};

class Image
{
public:
	static constexpr int numChannels = 4;
	unsigned char* getDataPtr() { return data.data(); }
	ImageInfo imageInfo;
	size_t getSizeBytes() const { return imageInfo.width * imageInfo.height * numChannels * sizeof(unsigned char); }
	void loadFromFile(std::string filename);
	static void getImageInfo(std::string filename, ImageInfo& imageInfo);
protected:
	std::vector<unsigned char> data;
};