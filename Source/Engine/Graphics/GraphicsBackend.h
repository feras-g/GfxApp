#pragma once

#include <Engine/Graphics/GraphicsResourceDescs.hpp>

class GraphicsBackend
{
public:
	virtual bool init() = 0;
	virtual bool createSwapchain(SwapchainDesc desc) = 0;
	virtual ~GraphicsBackend() = default;
protected:
};