#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RESOURCEMANAGER_RESOURCEMANAGER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RESOURCEMANAGER_RESOURCEMANAGER_HPP

#include "Graphics/ResourceManager/ResourceHandle.hpp"
#include "Graphics/RenderBackend/RenderBackendContext.hpp"

#include "Utils/Assert.hpp"

#include <vector>

template<typename T>
class ResourceManager
{
public:
	ResourceManager() = default;

	ResourceHandle Add(T& resource);
	T* GetResourcePtr(const ResourceHandle& resourceHandle);
	T const * GetConstResourcePtr(const ResourceHandle& resourceHandle) const;

	bool Exists(const ResourceHandle& resourceHandle) const;
	void Destroy(const ResourceHandle& resourceHandle, const RenderBackendContext& context);
	void DestroyAll(const RenderBackendContext& context);
protected:
	std::vector<T> m_Resources;

	ResourceManager<T>(const ResourceManager<T>& other) = delete;
	ResourceManager<T>(ResourceManager<T>&& other) = delete;
	ResourceManager<T>& operator=(const ResourceManager<T>& other) = delete;
	ResourceManager<T>& operator=(ResourceManager<T>&& other) = delete;
};

template<typename T>
ResourceHandle ResourceManager<T>::Add(T& resource)
{
	static uint16_t magicNumber = 0;

	ResourceHandle handle;
	handle.index = (uint16_t)m_Resources.size();
	handle.magicNumber = magicNumber++;

	resource.magicNumber = handle.magicNumber;

	m_Resources.push_back(resource);

	return handle;
}

template<typename T>
T const* ResourceManager<T>::GetConstResourcePtr(const ResourceHandle& resourceHandle) const
{
	if (resourceHandle.index < m_Resources.size())
	{
		if (m_Resources[resourceHandle.index].magicNumber == resourceHandle.magicNumber)
		{
			return &m_Resources[resourceHandle.index];
		}
	}

	return nullptr;
}

template<typename T>
T* ResourceManager<T>::GetResourcePtr(const ResourceHandle& resourceHandle)
{
	if (resourceHandle.index < m_Resources.size() && resourceHandle.IsValid())
	{
		if (m_Resources[resourceHandle.index].magicNumber == resourceHandle.magicNumber)
		{
			return &m_Resources[resourceHandle.index];
		}
	}

	return nullptr;
}

template<typename T>
bool ResourceManager<T>::Exists(const ResourceHandle& resourceHandle) const
{
	if (not resourceHandle.IsValid())
	{
		return false;
	}

	ENGINE_ASSERT(resourceHandle.index >= 0 && resourceHandle.index < m_Resources.size());

	return resourceHandle.magicNumber == m_Resources[resourceHandle.index].magicNumber;
}

template<typename T>
void ResourceManager<T>::Destroy(const ResourceHandle& resourceHandle, const RenderBackendContext& context)
{
	if (Exists(resourceHandle))
	{
		m_Resources[resourceHandle.index].Destroy(context);
		m_Resources.erase(m_Resources.begin() + resourceHandle.index);
	}
}

template<typename T>
void ResourceManager<T>::DestroyAll(const RenderBackendContext& context)
{
	for (T& resource : m_Resources)
	{
		resource.Destroy(context);
		resource.magicNumber = 0xFFFF;
	}
	m_Resources.clear();
}

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RESOURCEMANAGER_RESOURCEMANAGER_HPP
