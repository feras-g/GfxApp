#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#include <Engine/Graphics/GraphicsBackend.h>
#include <Engine/Graphics/Vulkan/VulkanContext.h>
#include <Engine/Graphics/Vulkan/VulkanSwapchain.h>

class GraphicsBackendVulkan : public GraphicsBackend
{
public:
	bool init() final override;
    void cleanup() final override;
	bool createSwapchain(Swapchain* desc, WindowHandle window) override;
    virtual CommandBuffer beginCommandBuffer(QueueFamily queueFamily) override;
    virtual void submitCommandBuffer(QueueFamily queueFamily) override;
    virtual void acquireNextSwapchainImage() override;
    virtual void presentSwapchainImage() override;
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

    std::unique_ptr<VulkanSwapchain> m_swapchain;

	/*
     *	A Frame describes the set of rendering resources that the GPU and CPU can work on.
     */
	struct Frame
	{
		/* Stores the command buffers for each queue family */
        std::array<VkCommandBuffer, QueueFamily::COUNT> cmdBuffer = { VK_NULL_HANDLE };
        std::array<VkCommandPool, QueueFamily::COUNT> cmdPool = { VK_NULL_HANDLE };

		/* Signaled by vkAcquireNextImageKHR when a presentable image is acquired/available */
        VkSemaphore imageAcquiredSemaphore = VK_NULL_HANDLE;

        /* Signaled by vkQueueSubmit when submitted command buffer has completed execution */
        std::array<VkFence, QueueFamily::COUNT> cmdBufferCompletedExecutionFence = { VK_NULL_HANDLE };
        VkSemaphore queueSubmitSemaphore = VK_NULL_HANDLE;
	};

	/* 
     * Internal function creating the Vulkan resources needed by a frame
     */
    bool createFramesVulkan();

	/*
	 *	 Pipeling frames allows the GPU and CPU to still have work to perform
	 *   when either one finishes early, avoiding idle times. Recommanded number of frames in flight is 2.
	 *   This number is NOT linked to the number of swapchain images.
	 */
	std::array<Frame, GraphicsBackend::NUM_FRAMES_IN_FLIGHT> frames;

    constexpr Frame& getCurrentFrame() { return frames[getCurrentFrameIndex()]; };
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