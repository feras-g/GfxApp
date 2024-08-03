#pragma once

#include <Core/PlatformDefinitions.h>
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/ResourceManager/TextureManager.h>
#include <Core/Util/ResourceDeletionQueue.hpp>

/*
 * RenderBackend is a Graphics API agnostic interface responsible 
 * for the creation, usage and destruction of graphics API device and resources.
 * 
 * Graphics API specific implementation is derived in classes
 * having "RenderBackendApiName" naming convention.
 * 
 */

class RenderBackend
{
public:
	const char* debugName = "Unknown API";

	/*
	 *	 Pipeling frames allows the GPU and CPU to still have work to perform
	 *   when either one finishes early, avoiding idle times. Recommanded number of frames in flight is 2.
	 *   This number is NOT linked to the number of swapchain images.
	 */
	static constexpr uint32_t NUM_FRAMES_IN_FLIGHT = 2;

public:
	virtual bool init() = 0;
	virtual void cleanup() = 0;

	virtual CommandBuffer beginCommandBuffer(QueueFamily queueFamily) = 0;
	virtual void submitCommandBuffer(QueueFamily queueFamily) = 0;
	virtual void acquireNextSwapchainImage() = 0;
	virtual void presentSwapchainImage() = 0;
	virtual void beginRenderPass(std::span<RenderPassAttachment> attachments) = 0;
	virtual void beginRenderPassSwapchain() = 0;
	virtual void endRenderPass() = 0;

	/* Waits for the GPU to complete work on all its the queues and become idle */
	virtual void waitIdleGPU() = 0;

	/* Draw commands */
	virtual void draw(uint32_t vertexCount, uint32_t firstVertex) = 0;
	virtual void drawIndexed(uint32_t indexCount, uint32_t firstIndex) = 0;

	/* State setting commands */
	virtual void setViewports(uint32_t viewportCount, ViewportDesc viewportDescs[MAX_VIEWPORTS]) = 0;
	virtual void setScissors(uint32_t scissorCount, Rect scissorDescs[MAX_SCISSORS]) = 0;

	/* Creates a swapchain
	 *
	 * param[in,out] swapchainDesc The swapchain description and object wrapper
	 * param[in]     window        The handle to the window
	 *
	 * return True if resource was created, False if not
	 */
	virtual bool createSwapchain(Swapchain& swapchain, WindowHandle window) = 0;

	/* Creates a texture
	*
	* param[in, out] texture The texture description and object wrapper
	*
	* return True if resource was created, False if not
	*/
	virtual bool createTexture(Texture& textureDesc) = 0;

	/* Creates a graphics pipeline
	 *
	 * param[in, out] graphicsPipeline The wrapper containing the graphicsPipeline description and API handle
	 * param[in, out] renderPass	   The wrapper containing the render pass description
	 *
	 * return True if resource was created, False if not
	 */
	virtual bool createGraphicsPipeline(GraphicsPipeline& graphicsPipeline, const RenderPassDesc& renderPass) = 0;

	virtual ~RenderBackend() = default;

	std::unique_ptr<Swapchain> prevSwapchain;

	virtual void pushToDeletionQueue(const std::function<void()>& destroyFunctionCall) { m_deletionQueue.push(destroyFunctionCall); };

protected:
	ResouceDeletionQueue m_deletionQueue;
	uint32_t m_frameIndex = 0;
	TextureManager m_textureManager;
};