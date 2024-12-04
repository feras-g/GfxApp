#pragma once

#include <vector>
#include <string>

struct ImageInfo
{
	int width = 0;
	int height = 0 ;
	int channels = 0;
};

class Image
{
public:
	static constexpr int numChannels = 4;
	unsigned char* getDataPtr() 
	{ 
		if (data.empty())
		{
			return nullptr;
		}
		return data.data();
	}
	ImageInfo imageInfo;
	size_t getSizeBytes() const { return imageInfo.width * imageInfo.height * numChannels * sizeof(unsigned char); }
	void loadFromFile(std::string filename);
	static void getImageInfo(std::string filename, ImageInfo& imageInfo);
protected:
	std::vector<unsigned char> data;
};