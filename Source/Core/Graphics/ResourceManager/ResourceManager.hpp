#pragma once

#include <Core/Graphics/Components/ResourceHandle.h>
#include <Core/Util/Assert.hpp>

#include <vector>

template<typename T>
class ResourceManager
{
public:
	ResourceManager() = default;

	ResourceHandle add(T resource);
	T const & getRefToConstResource(const ResourceHandle& resourceHandle) const;
	T& getRefToResource(const ResourceHandle& resourceHandle);

	void destroyAll();

protected:
	std::vector<T> m_resources;
	ResourceManager<T>(const ResourceManager<T>& other) = delete;
	ResourceManager<T>(ResourceManager<T>&& other) = delete;
	ResourceManager<T>& operator=(const ResourceManager<T>& other) = delete;
	ResourceManager<T>& operator=(ResourceManager<T>&& other) = delete;
};

template<typename T>
inline ResourceHandle ResourceManager<T>::add(T resource)
{
	static uint16_t magicNumber = 0;

	ResourceHandle handle;
	handle.index = m_resources.size();
	handle.magicNumber = magicNumber++;

	resource.magicNumber = handle.magicNumber;
	m_resources.push_back(resource);

	return handle;
}

template<typename T>
inline T const & ResourceManager<T>::getRefToConstResource(const ResourceHandle& resourceHandle) const
{
	uint32_t index = resourceHandle.index;
	ENGINE_ASSERT(index < m_resources.size());
	ENGINE_ASSERT(m_resources[index].magicNumber == resourceHandle.magicNumber);
	return m_resources[index];
}

template<typename T>
inline T& ResourceManager<T>::getRefToResource(const ResourceHandle& resourceHandle)
{
	uint32_t index = resourceHandle.index;
	ENGINE_ASSERT(index < m_resources.size());
	ENGINE_ASSERT(m_resources[index].magicNumber == resourceHandle.magicNumber);
	return m_resources[index];
}

template<typename T>
inline void ResourceManager<T>::destroyAll()
{
	for (T& resource : m_resources)
	{
		resource.destroy();
		resource.magicNumber = 0xFFFF;
	}
}
