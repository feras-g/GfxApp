#ifndef GFXAPP_CORE_INCLUDE_IMAGE_IMAGE_HPP
#define GFXAPP_CORE_INCLUDE_IMAGE_IMAGE_HPP

#include <vector>
#include <string>
#include <climits>

struct ImageInfo
{
	int width = 0;
	int height = 0;
	int channels = 0;
};

class Image
{
public:
	
	const uint8_t* GetData() const
	{ 
		if (m_Data.empty())
		{
			return nullptr;
		}
		return m_Data.data();
	}

	
	uint8_t* GetData()
	{ 
		if (m_Data.empty())
		{
			return nullptr;
		}
		return m_Data.data();
	}

	const ImageInfo& GetImageInfo() const
	{
		return imageInfo;
	}

	size_t GetSizeBytes() const
	{ 
		return m_Data.size();
	}

	void LoadFromFile(const std::string& filename);
	void LoadFromMemory(const uint8_t* buffer, size_t bufferSizeBytes);

protected:
	ImageInfo imageInfo;

	std::vector<uint8_t> m_Data;
};

#endif  // GFXAPP_CORE_INCLUDE_IMAGE_IMAGE_HPP
