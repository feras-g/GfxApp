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

    /* Internal function creating a Vulkan swapchain
     * 
     * param[in,out] swapchainDesc The generic swapchain description
     * param[out]    swapchain     The vulkan swapchain to be created
     * param[in]     window        The handle to the window
     * 
     * return True if resource was created, False if not
     */
    bool createSwapchainVulkan(Swapchain* swapchainDesc, VulkanSwapchain* vkSwapchain, WindowHandle window);
};

/* Helper functions converting generic graphics enum values to Vulkan
 * 
 */
static constexpr VkFormat ConvertFormat(Format format)
{
    switch (format)
    {
    case Format::R8G8B8A8_UNORM:
        return VK_FORMAT_R8G8B8A8_UNORM;
    }

    return VK_FORMAT_UNDEFINED;
}

static constexpr VkColorSpaceKHR ConvertColorSpace(ColorSpace colorSpace)
{
    switch (colorSpace)
    {
    case ColorSpace::SRGB_NON_LINEAR:
        return VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    case ColorSpace::SCSRGB_HDR_LINEAR:
        return VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT;
    }

    return VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
}

#endif // ENGINE_CONFIG_VULKAN