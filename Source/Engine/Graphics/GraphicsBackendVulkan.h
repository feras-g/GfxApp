#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Graphics/Vulkan/VulkanDevice.h>
#include <Engine/Graphics/Vulkan/VulkanSwapchain.h>

class GraphicsBackendVulkan : public GraphicsBackend
{
public:
	bool init() final override;
	bool createSwapchain(SwapchainDesc desc) override;
	~GraphicsBackendVulkan() override;
protected:
	vk::Device m_device;
	vk::Swapchain m_swapchain;
};

static constexpr VkFormat ConvertFormat(Format format)
{
    switch (format)
    {
    case Format::R8G8B8A8_UNORM:
        return VK_FORMAT_R8G8B8A8_UNORM;
    }

    return VK_FORMAT_UNDEFINED;
}

#endif // ENGINE_CONFIG_VULKAN