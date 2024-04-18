#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Graphics/Vulkan/VulkanDevice.h>

class GraphicsBackendVulkan : public GraphicsBackend
{
public:
	bool init() final override;
	~GraphicsBackendVulkan() override;
protected: 
	vk::Device m_device;
};

#endif // ENGINE_CONFIG_VULKAN