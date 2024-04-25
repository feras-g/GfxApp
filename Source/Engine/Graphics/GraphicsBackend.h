#pragma once

#include <Engine/Core/PlatformDefinitions.h>
#include <Engine/Graphics/GraphicsResources.hpp>

class GraphicsBackend
{
public:
	virtual bool init() = 0;
	virtual bool createSwapchain(Swapchain* swapchain, WindowHandle window) = 0;
	virtual ~GraphicsBackend() = default;
protected:
};