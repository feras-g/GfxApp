#pragma once

#include <Core/Graphics/Components/ResourceHandle.h>
#include <Core/Util/Assert.hpp>

#include <vector>

template<typename T>
class ResourceManager
{
public:
	ResourceManager() = default;

	ResourceHandle add(T& resource);
	T const * getPtrToConstResource(const ResourceHandle& resourceHandle) const;
	T* getPtrToResource(const ResourceHandle& resourceHandle);

	bool exists(const ResourceHandle& resourceHandle) const;

	void destroy(const ResourceHandle& resourceHandle);
	void destroyAll();

protected:
	std::vector<T> m_resources;
	ResourceManager<T>(const ResourceManager<T>& other) = delete;
	ResourceManager<T>(ResourceManager<T>&& other) = delete;
	ResourceManager<T>& operator=(const ResourceManager<T>& other) = delete;
	ResourceManager<T>& operator=(ResourceManager<T>&& other) = delete;
};

template<typename T>
inline ResourceHandle ResourceManager<T>::add(T& resource)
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
inline T const * ResourceManager<T>::getPtrToConstResource(const ResourceHandle& resourceHandle) const
{
	if (resourceHandle.index < m_resources.size())
	{
		if (m_resources[resourceHandle.index].magicNumber == resourceHandle.magicNumber)
		{
			return &m_resources[resourceHandle.index];
		}
	}

	return nullptr;
}

template<typename T>
inline T* ResourceManager<T>::getPtrToResource(const ResourceHandle& resourceHandle)
{
	if (resourceHandle.index < m_resources.size())
	{
		if (m_resources[resourceHandle.index].magicNumber == resourceHandle.magicNumber)
		{
			return &m_resources[resourceHandle.index];
		}
	}

	return nullptr;
}

template<typename T>
inline bool ResourceManager<T>::exists(const ResourceHandle& resourceHandle) const
{
	if (not resourceHandle.isValid())
	{
		return false;
	}

	ENGINE_ASSERT(resourceHandle.index >= 0 && resourceHandle.index < m_resources.size());

	return resourceHandle.magicNumber == m_resources[resourceHandle.index].magicNumber;
}

template<typename T>
inline void ResourceManager<T>::destroy(const ResourceHandle& resourceHandle)
{
	if (exists(resourceHandle))
	{
		m_resources[resourceHandle.index].destroy();
		m_resources.erase(m_resources.begin() + resourceHandle.index);
	}
}

template<typename T>
inline void ResourceManager<T>::destroyAll()
{
	for (T& resource : m_resources)
	{
		resource.destroy();
		resource.magicNumber = 0xFFFF;
	}
	m_resources.clear();
}
