#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_GRAPHICSRESOURCE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_GRAPHICSRESOURCE_HPP

#include "Graphics/ResourceManager/ResourceHandle.hpp"
#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

/*
	An interface inherited by all generic graphics resource.

	struct ResourceDesc
	{
		// type1 propertyName1
		// type2 propertyName2
		// type3 propertyName3
		// type4 propertyName4
	};

	struct GenericResource : GraphicsResource
	{
		ResourceDesc desc;

		const char* debugName = nullptr;
		GraphicsResourceImpl* gfxApiObject = nullptr;
	};
*/

class GraphicsResource
{
public:
	friend class RenderBackend;
	friend class VulkanRenderBackend;

	const char* debugName = nullptr;
	bool IsValid() const { return handle.IsValid() || (graphicsApiObjectPtr != nullptr); }

	GraphicsResourceImpl* GetImpl() const { return graphicsApiObjectPtr; }
	void SetImpl(GraphicsResourceImpl* ptr) { graphicsApiObjectPtr = ptr; }
	ResourceHandle GetGfxApiResourceHandle() const { return handle; }
	virtual ~GraphicsResource() = default;
private:
	/* A pointer to the graphics API object wrapper */
	GraphicsResourceImpl* graphicsApiObjectPtr = nullptr;
	ResourceHandle handle = ResourceHandle::InvalidHandle(); // To be set only by render backends
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_GRAPHICSRESOURCE_HPP
