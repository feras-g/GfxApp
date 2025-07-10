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
	unsigned char* GetDataPtr() 
	{ 
		if (data.empty())
		{
			return nullptr;
		}
		return data.data();
	}
	ImageInfo imageInfo;
	size_t GetSizeBytes() const 
	{ 
		return data.size() * sizeof(unsigned char);
	}
	void LoadFromFile(std::string filename);
	void LoadFromMemory(unsigned char* buffer, size_t bufferSizeBytes);

protected:
	std::vector<unsigned char> data;
	void SetData(unsigned char* imdata);
};