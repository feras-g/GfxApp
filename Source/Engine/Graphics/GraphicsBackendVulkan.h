#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Graphics/Vulkan/VulkanContext.h>
#include <Engine/Graphics/Vulkan/VulkanSwapchain.h>
#include <Engine/Graphics/Vulkan/VulkanCommandBuffer.hpp>

class GraphicsBackendVulkan : public GraphicsBackend
{
public:
	bool init() final override;
    void cleanup() final override;
	bool createSwapchain(Swapchain* desc, WindowHandle window) override;
    virtual CommandBuffer beginCommandBuffer() override;
    virtual void submitCommandList() override;
	~GraphicsBackendVulkan() override;
protected:

    /* Internal function creating a Vulkan swapchain
     * 
     * param[in,out] swapchainDesc The generic swapchain description
     * param[out]    swapchain     The vulkan swapchain to be created
     * param[in]     window        The handle to the window
     * 
     * return True if resource was created, False if not
     */
    bool createSwapchainVulkan(Swapchain* swapchainDesc, VulkanSwapchain* vkSwapchain, WindowHandle window);

	/*
    * Holds the common objects related to a Vulkan context
    */
    VulkanContext m_context;

    /* Internal function creating a Vulkan context
     * 
     * Creates the device, physical device, instance and queue objects
     * 
     */
    bool createContextVulkan();

    std::unique_ptr<VulkanCommandBuffer> m_cmdBuffer;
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