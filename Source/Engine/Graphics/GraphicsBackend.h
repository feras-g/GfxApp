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

	const char* debugName = "Unknown API";

	/* The number of frames the CPU and GPU can work on at the same time */
	static constexpr uint32_t NUM_FRAMES_IN_FLIGHT = 2;

	/* The index of the frame currently being recorded */
	constexpr uint32_t getCurrentFrameIndex() { return m_numSubmittedFrames % NUM_FRAMES_IN_FLIGHT; }
public:
	virtual bool init() = 0;
	virtual void cleanup() = 0;
	virtual bool createSwapchain(Swapchain* swapchain, WindowHandle window) = 0;

	/* Creates a texture 
	 *
	 * param[in, out] desc    The texture description
	 * param[in, out] texture The handle to the created texture if successful
	 *
	 * return True if resource was created, False if not
	 */
	virtual bool createTexture(TextureDesc& desc, Texture* texture) = 0;
	virtual CommandBuffer beginCommandBuffer(QueueFamily queueFamily) = 0;
	virtual void submitCommandBuffer(QueueFamily queueFamily) = 0;
	virtual void acquireNextSwapchainImage() = 0;
	virtual void presentSwapchainImage() = 0;
	virtual void beginRenderPass(std::span<RenderPassAttachment> attachments) = 0;
	virtual void endRenderPass() = 0;

	/* Waits for the GPU to complete work on all its the queues and become idle */
	virtual void waitForIdleGPU() = 0;

	virtual ~GraphicsBackend() = default;

	std::unique_ptr<CommandBuffer> cmdBuffer;
	std::unique_ptr<Swapchain> swapchain;

protected:
	ResouceDeletionQueue m_deletionQueue;
	uint32_t m_numSubmittedFrames = 0;
};