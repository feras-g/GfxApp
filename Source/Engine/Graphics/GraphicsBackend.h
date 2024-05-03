#pragma once

#include <Engine/Core/PlatformDefinitions.h>
#include <Engine/Graphics/GraphicsResources.hpp>
#include <Engine/Util/ResourceDeletionQueue.hpp>

/*
 * GraphicsBackend is a Graphics API agnostic interface responsible 
 * for the creation, usage and destruction of graphics resources.
 * 
 * Graphics API specific implementation is derived in classes
 * having "GraphicsBackenApiName" convention.
 * 
 */

class GraphicsBackend
{
public:
	virtual bool init() = 0;
	virtual void cleanup() = 0;
	virtual bool createSwapchain(Swapchain* swapchain, WindowHandle window) = 0;
	virtual CommandBuffer beginCommandBuffer() = 0;
	virtual void submitCommandList() = 0;
	virtual ~GraphicsBackend() = default;
protected:
	ResouceDeletionQueue m_deletionQueue;
};