#pragma once

#include <Core/Graphics/ResourceManager/ResourceHandle.hpp>

/*
	Contains cross-API graphics resource description
	Each resource definition follows the following schema

	struct ResourceDesc
	{
		// type1 propertyName1
		// type2 propertyName2
		// type3 propertyName3
		// type4 propertyName4
	};

	struct Resource : GraphicsApiResource
	{
		ResourceDesc desc;

		const char* debugName = nullptr;
		void* gfxApiObject = nullptr;
	};
*/

class GraphicsApiResource
{
public:
	friend class RenderBackend;
	friend class VulkanRenderBackend;

	const char* debugName = nullptr;
	bool IsValid() const { return handle.IsValid() || (graphicsApiObjectPtr != nullptr); }

	void* GetGfxApiResourcePtr() const { return graphicsApiObjectPtr; }
	void SetGfxApiResourcePtr(void* ptr) { graphicsApiObjectPtr = ptr; }
	void SetGfxApiResourceHandle(ResourceHandle resHandle) { handle = resHandle; };
	ResourceHandle GetGfxApiResourceHandle() const { return handle; }
	virtual ~GraphicsApiResource() = default;
private:
	/* A pointer to the graphics API object wrapper */
	void* graphicsApiObjectPtr = nullptr; 
	ResourceHandle handle = ResourceHandle::InvalidHandle(); // To be set only by render backends
};