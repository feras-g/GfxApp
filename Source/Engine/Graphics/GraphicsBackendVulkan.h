#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Graphics/Vulkan/VulkanDevice.h>
#include <Engine/Graphics/Vulkan/VulkanSwapchain.h>

class GraphicsBackendVulkan : public GraphicsBackend
{
public:
	bool init() final override;
	bool createSwapchain(Swapchain* desc, WindowHandle window) override;
	~GraphicsBackendVulkan() override;
protected:
	vk::Device m_device;

    /* Internal function to create a Vulkan swapchain
     * 
     * param[in,out] swapchainDesc The generic swapchain description
     * param[out]    swapchain     The vulkan swapchain to be created
     * param[in]     window        The handle to the window
     * 
     * return True if resource was created, False if not
     */
    bool createSwapchainVulkan(Swapchain* swapchainDesc, VulkanSwapchain* vkSwapchain, WindowHandle window);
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