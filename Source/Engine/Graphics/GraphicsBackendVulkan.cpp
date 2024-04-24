#ifdef ENGINE_CONFIG_VULKAN
#include "GraphicsBackendVulkan.h"

#include <stdio.h>

bool GraphicsBackendVulkan::init()
{
    if (m_device.init() == VK_SUCCESS)
    {
        printf("Initialized Vulkan Graphics Backend\n");
        return true;
    }

    return false;
}

bool GraphicsBackendVulkan::createSwapchain(SwapchainDesc desc)
{
    // cast generic swapchain to vulkan specific swapchain
    // create vulkan swapchain
    return false;
}

GraphicsBackendVulkan::~GraphicsBackendVulkan()
{
}
#endif ENGINE_CONFIG_VULKAN // ENGINE_CONFIG_VULKAN
