#ifdef ENGINE_PLATFORM_VULKAN

#include "VulkanRenderBackend.h"

bool VulkanRenderBackend::init()
{
	debugName = "Vulkan";
	bool success = createVulkanContext();

	if (success)
	{
		isVulkanContextCreated = true;
	}

	success = createVulkanFrames();
	createSingleUseCmdBuffers();
    return success;
}

void VulkanRenderBackend::cleanup()
{
	vkDeviceWaitIdle(m_vulkanContext.device);
	vkDestroySwapchainKHR(m_vulkanContext.device, m_swapchain->swapchain, nullptr);
	for (uint32_t i = 0; i < m_swapchain->images.size(); i++)
	{
		vkDestroyImageView(m_vulkanContext.device, m_swapchain->imageViews[i], nullptr);
	}

	vkDestroySurfaceKHR(m_vulkanContext.instance, m_swapchain->surface, nullptr);
	m_deletionQueue.execute();

	m_textureManager.destroyAll();
	m_bufferManager.destroyAll();

	vkDestroyDevice(m_vulkanContext.device, nullptr);

#ifdef ENGINE_DEBUG_BUILD
	// Destroy the callback after destroying device to still catch device validation errors during device destruction
	m_vulkanContext.fpDestroyDebugUtilsMessengerEXT(m_vulkanContext.instance, m_vulkanContext.debugUtilsMessenger, nullptr);
#endif // ENGINE_DEBUG_BUILD
	vkDestroyInstance(m_vulkanContext.instance, nullptr);
}

bool VulkanRenderBackend::createSwapchain(Swapchain& swapchain, WindowHandle window)
{
	if (m_swapchain == nullptr)
	{
		m_swapchain = std::make_unique<VulkanSwapchain>();
	}

	VkResult res = VK_SUCCESS;
	VkSwapchainKHR oldSwapchain = m_swapchain->swapchain;

	if (m_swapchain->surface == VK_NULL_HANDLE)
	{
#ifdef _WIN32
		VkWin32SurfaceCreateInfoKHR create_info = {};
		create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
		create_info.hinstance = GetModuleHandle(nullptr);
		create_info.hwnd = window;
		res = vkCreateWin32SurfaceKHR(m_vulkanContext.instance, &create_info, nullptr, &m_swapchain->surface);
		ENGINE_ASSERT(res == VK_SUCCESS);
#endif // _WIN32
	}

	VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
	res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_vulkanContext.physicalDevice, m_swapchain->surface, &surfaceCapabilities);

	if (res == VK_SUCCESS)
	{
		uint32_t imageCount = std::max(swapchain.desc.imageCount, surfaceCapabilities.minImageCount);

		VkSwapchainCreateInfoKHR swapchainCreateInfo = {};
		swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		swapchainCreateInfo.surface = m_swapchain->surface;
		swapchainCreateInfo.minImageCount = imageCount;
		swapchainCreateInfo.imageFormat = ConvertFormat(swapchain.desc.format);
		swapchainCreateInfo.imageColorSpace = ConvertColorSpace(swapchain.desc.colorSpace);
		swapchainCreateInfo.imageExtent.width = m_swapchain->width = swapchain.desc.width;
		swapchainCreateInfo.imageExtent.height = m_swapchain->height = swapchain.desc.height;
		swapchainCreateInfo.imageArrayLayers = 1;
		swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapchainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
		swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		swapchainCreateInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
		swapchainCreateInfo.clipped = VK_TRUE;
		swapchainCreateInfo.oldSwapchain = oldSwapchain;

		res = vkCreateSwapchainKHR(m_vulkanContext.device, &swapchainCreateInfo, nullptr, &m_swapchain->swapchain);
		ENGINE_ASSERT(res == VK_SUCCESS);

		/* Destroy old swapchain in case we recreated it */
		if (oldSwapchain != VK_NULL_HANDLE)
		{
			for (uint32_t i = 0; i < m_swapchain->imageViews.size(); i++)
			{
				vkDestroyImageView(m_vulkanContext.device, m_swapchain->imageViews[i], nullptr);
			}
			m_swapchain->imageViews.clear();
			vkDestroySwapchainKHR(m_vulkanContext.device, oldSwapchain, nullptr);
		}

		// Get presentable images
		uint32_t image_count;
		res = vkGetSwapchainImagesKHR(m_vulkanContext.device, m_swapchain->swapchain, &image_count, nullptr);
		ENGINE_ASSERT(res == VK_SUCCESS);

		m_swapchain->images.resize(image_count);
		res = vkGetSwapchainImagesKHR(m_vulkanContext.device, m_swapchain->swapchain, &image_count, m_swapchain->images.data());
		ENGINE_ASSERT(res == VK_SUCCESS);

		/* Create image views */
		m_swapchain->imageViews.resize(image_count);
		for (uint32_t i = 0; i < image_count; i++)
		{
			VkImageViewCreateInfo imageViewCreateInfo = {};
			imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			imageViewCreateInfo.flags = 0;
			imageViewCreateInfo.image = m_swapchain->images[i];
			imageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			imageViewCreateInfo.format = swapchainCreateInfo.imageFormat;
			imageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
			imageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
			imageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
			imageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
			imageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			imageViewCreateInfo.subresourceRange.baseMipLevel = 0;
			imageViewCreateInfo.subresourceRange.levelCount = 1;
			imageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
			imageViewCreateInfo.subresourceRange.layerCount = 1;

			vkCreateImageView(m_vulkanContext.device, &imageViewCreateInfo, nullptr, &m_swapchain->imageViews[i]);
		}

		/* Create semaphore on initial swapchain creation */
		if (swapchainCreateInfo.oldSwapchain == VK_NULL_HANDLE)
		{
			for (uint32_t frameIndex = 0; frameIndex < NUM_FRAMES_IN_FLIGHT; frameIndex++)
			{
				Frame& frame = m_frames[frameIndex];
				if (frame.imageAcquiredSemaphore == VK_NULL_HANDLE)
				{
					VkSemaphoreCreateInfo semaphoreInfo = {};
					semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
					vkCreateSemaphore(m_vulkanContext.device, &semaphoreInfo, nullptr, &frame.imageAcquiredSemaphore);
					pushToDeletionQueue([=]() { vkDestroySemaphore(m_vulkanContext.device, frame.imageAcquiredSemaphore, nullptr); });
				}
			}
		}

		swapchain.gfxApiObjectPtr = m_swapchain->swapchain;

		if (prevSwapchain == nullptr)
		{
			prevSwapchain = std::make_unique<Swapchain>();
			*prevSwapchain = swapchain;
		}
		return true;
	}

	return false;
}

bool VulkanRenderBackend::createTexture(Texture& texture, const void* initialData, size_t initialDataSize)
{
	VkImageCreateInfo imageCreateInfo = {};

	imageCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	imageCreateInfo.flags = 0;
	imageCreateInfo.imageType = ConvertImageType(texture.desc.imageType);
	imageCreateInfo.format = ConvertFormat(texture.desc.format);
	imageCreateInfo.extent = { .width = texture.desc.width, .height = texture.desc.height, .depth = texture.desc.depth };
	imageCreateInfo.mipLevels = texture.desc.mipLevels;
	imageCreateInfo.arrayLayers = texture.desc.arrayLayers;
	imageCreateInfo.samples = (VkSampleCountFlagBits)texture.desc.sampleCount;
	imageCreateInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	imageCreateInfo.usage = 0;

	VkMemoryPropertyFlags optimalMemoryType = 0;

	if ((texture.desc.imageUsage & TextureDesc::Usage::COLOR_ATTACHMENT) == TextureDesc::Usage::COLOR_ATTACHMENT)
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		optimalMemoryType |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	}
	if ((texture.desc.imageUsage & TextureDesc::Usage::DEPTH_STENCIL_ATTACHMENT) == TextureDesc::Usage::DEPTH_STENCIL_ATTACHMENT)
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		optimalMemoryType |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	}
	if ((texture.desc.imageUsage & TextureDesc::Usage::SAMPLED) == TextureDesc::Usage::SAMPLED)
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
		optimalMemoryType |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	}
	if ((texture.desc.imageUsage & TextureDesc::Usage::STORAGE) == TextureDesc::Usage::STORAGE)
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
		optimalMemoryType |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	}
	if ((texture.desc.imageUsage & TextureDesc::Usage::TRANSFER_DST) == TextureDesc::Usage::TRANSFER_DST || initialData != nullptr)
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
		optimalMemoryType |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	}

	imageCreateInfo.sharingMode = m_vulkanContext.queueFamilyIndices.size() ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
	imageCreateInfo.queueFamilyIndexCount = (uint32_t)m_vulkanContext.queueFamilyIndices.size();
	imageCreateInfo.pQueueFamilyIndices = m_vulkanContext.queueFamilyIndices.data();
	imageCreateInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	texture.gfxApiResourceHandle = m_textureManager.add(VulkanTexture());
	VulkanTexture& vulkanTexture = m_textureManager.getRefToResource(texture.gfxApiResourceHandle);

	VkResult result = vkCreateImage(m_vulkanContext.device, &imageCreateInfo, nullptr, &vulkanTexture.image);
	ENGINE_ASSERT(VK_SUCCESS == result);

	if (initialData != nullptr)
	{
		/* Allocate GPU memory for image */
		VkMemoryRequirements imgMemoryRequirements = {};
		vkGetImageMemoryRequirements(m_vulkanContext.device, vulkanTexture.image, &imgMemoryRequirements);
		
		VkMemoryAllocateInfo imgMemoryAllocateInfo = {};
		imgMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		imgMemoryAllocateInfo.allocationSize = imgMemoryRequirements.size;

		int32_t memoryTypeIndex = findMemoryTypeIndex(&m_vulkanContext.physicalDeviceMemoryProperties, imgMemoryRequirements.memoryTypeBits, optimalMemoryType);

		if (memoryTypeIndex == -1)
		{
			memoryTypeIndex = findMemoryTypeIndex(&m_vulkanContext.physicalDeviceMemoryProperties, imgMemoryRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
		}
		imgMemoryAllocateInfo.memoryTypeIndex = memoryTypeIndex;
		vkAllocateMemory(m_vulkanContext.device, &imgMemoryAllocateInfo, nullptr, &vulkanTexture.memory);
		vkBindImageMemory(m_vulkanContext.device, vulkanTexture.image, vulkanTexture.memory, 0);

		/* Copy initial data to image memory */
		Buffer buffer;
		buffer.desc.usage = BufferDesc::Usage::TRANSFER_SRC;
		createBuffer(buffer, initialData, initialDataSize);

		CommandBuffer cmdBuffer;
		beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::TRANSFER);

		VkBufferImageCopy copyRegion = {};
		copyRegion.bufferOffset = 0;
		copyRegion.imageExtent = imageCreateInfo.extent;
		copyRegion.imageOffset = { 0,0,0 };
		copyRegion.bufferImageHeight = 0;
		copyRegion.bufferRowLength = 0;
		copyRegion.bufferOffset = 0;
		copyRegion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		copyRegion.imageSubresource.baseArrayLayer = 0;
		copyRegion.imageSubresource.layerCount = 1;
		copyRegion.imageSubresource.mipLevel = 0;

		addImageMemoryBarrier(cmdBuffer, texture, ImageLayout::TRANSFER_DST);
		
		vkCmdCopyBufferToImage(*static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr), 
			m_bufferManager.getRefToResource(buffer.gfxApiResourceHandle).buffer, vulkanTexture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);

		submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::TRANSFER);
	}

	return true;
}

bool VulkanRenderBackend::createBuffer(Buffer& buffer, const void* initialData, size_t initialDataSize)
{
	ResourceHandle bufferHandle = m_bufferManager.add(VulkanBuffer());
	VulkanBuffer& vulkanBuffer = m_bufferManager.getRefToResource(bufferHandle);

	ENGINE_ASSERT(buffer.desc.usage != BufferDesc::INVALID);

	VkBufferCreateInfo bufferInfo = {};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.usage = buffer.desc.usage;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	bufferInfo.size = initialDataSize;

	ENGINE_ASSERT(VK_SUCCESS == vkCreateBuffer(m_vulkanContext.device, &bufferInfo, nullptr, &vulkanBuffer.buffer));
	buffer.gfxApiResourceHandle = bufferHandle;

	if (initialData != nullptr)
	{
		VkMemoryRequirements bufferMemoryRequirements = {};
		vkGetBufferMemoryRequirements(m_vulkanContext.device, vulkanBuffer.buffer, &bufferMemoryRequirements);

		VkMemoryPropertyFlags memoryType = 0;

		if (
			!!(buffer.desc.usage & BufferDesc::INDEX_BUFFER) ||
			!!(buffer.desc.usage & BufferDesc::VERTEX_BUFFER) ||
			!!(buffer.desc.usage & BufferDesc::STORAGE_BUFFER) ||
			!!(buffer.desc.usage & BufferDesc::STORAGE_TEXEL_BUFFER) ||
			!!(buffer.desc.usage & BufferDesc::UNIFORM_BUFFER) ||
			!!(buffer.desc.usage & BufferDesc::UNIFORM_TEXEL_BUFFER ||
			!!(buffer.desc.usage & BufferDesc::TRANSFER_DST)))
		{
			memoryType |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		}

		if (!!(buffer.desc.usage & BufferDesc::TRANSFER_SRC))	// Likely a staging buffer
		{
			memoryType |= VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
		}

		VkMemoryAllocateInfo bufferMemoryAllocateInfo = {};
		bufferMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;

		int32_t memoryTypeIndex = findMemoryTypeIndex(&m_vulkanContext.physicalDeviceMemoryProperties, bufferMemoryRequirements.memoryTypeBits, memoryType);

		if (memoryTypeIndex == -1)
		{
			LOG_INFO("{}", memoryTypeIndex);
		}

		bufferMemoryAllocateInfo.memoryTypeIndex = memoryTypeIndex;
		bufferMemoryAllocateInfo.allocationSize = initialDataSize;
		ENGINE_ASSERT(VK_SUCCESS == vkAllocateMemory(m_vulkanContext.device, &bufferMemoryAllocateInfo, nullptr, &vulkanBuffer.memory));
		vkBindBufferMemory(m_vulkanContext.device, vulkanBuffer.buffer, vulkanBuffer.memory, 0);

		void* mappedData;
		vkMapMemory(m_vulkanContext.device, vulkanBuffer.memory, 0, initialDataSize, 0, &mappedData);
		memcpy(mappedData, initialData, initialDataSize);
		vkUnmapMemory(m_vulkanContext.device, vulkanBuffer.memory);

	}

	return true;
}

void VulkanRenderBackend::beginFrameCommandBuffer(CommandBuffer& cmdBuffer, QueueFamily queueFamily)
{
	ENGINE_ASSERT(queueFamily < QueueFamily::COUNT);

	Frame& frame = getCurrentFrame();

	/* Make sure the next command buffer to be recorded is available */
	VkResult result = vkWaitForFences(m_vulkanContext.device, 1, &frame.cmdBufferCompletedExecutionFence[queueFamily], VK_TRUE, UINT64_MAX);
	ENGINE_ASSERT(VK_SUCCESS == result);
	/* Fence must be in an unsignaled state */
	result = vkResetFences(m_vulkanContext.device, 1, &frame.cmdBufferCompletedExecutionFence[queueFamily]);
	ENGINE_ASSERT(VK_SUCCESS == result);
	cmdBuffer.gfxApiObjectPtr = &frame.cmdBuffer[queueFamily];

	VkCommandBufferBeginInfo beginInfo = {};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	ENGINE_ASSERT(VK_SUCCESS == vkBeginCommandBuffer(frame.cmdBuffer[queueFamily], &beginInfo));
}

void VulkanRenderBackend::submitFrameCommandBuffer(QueueFamily queueFamily)
{
	ENGINE_ASSERT(queueFamily < QueueFamily::COUNT);

	Frame& frame = getCurrentFrame();

	VkImageMemoryBarrier transitionToPresent = {};
	transitionToPresent.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	transitionToPresent.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	transitionToPresent.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
	transitionToPresent.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	transitionToPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	transitionToPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToPresent.image = m_swapchain->images[m_swapchain->acquiredImageIndex];
	transitionToPresent.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	transitionToPresent.subresourceRange.baseMipLevel = 0;
	transitionToPresent.subresourceRange.levelCount = 1;
	transitionToPresent.subresourceRange.baseArrayLayer = 0;
	transitionToPresent.subresourceRange.layerCount = 1;
	vkCmdPipelineBarrier(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE, 1, &transitionToPresent);

	VkCommandBuffer& cmdBuffer = getCurrentFrame().cmdBuffer[queueFamily];

	vkEndCommandBuffer(getCurrentFrame().cmdBuffer[queueFamily]);

	VkSubmitInfo submitInfo = {};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &cmdBuffer;
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &frame.queueSubmitSemaphore;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = &frame.imageAcquiredSemaphore;

	VkPipelineStageFlags waitDstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	submitInfo.pWaitDstStageMask = &waitDstStage;

	vkQueueSubmit(m_vulkanContext.getQueue(queueFamily), 1, &submitInfo, frame.cmdBufferCompletedExecutionFence[queueFamily]);

	if (m_isRenderingToSwapchain)
	{
		presentSwapchainImage();
	}

	m_frameIndex = (m_frameIndex + 1) % NUM_FRAMES_IN_FLIGHT;
}

void VulkanRenderBackend::acquireNextSwapchainImage()
{
	Frame& frame = getCurrentFrame();
	
	VkResult result = vkAcquireNextImageKHR(m_vulkanContext.device, m_swapchain->swapchain, UINT64_MAX, frame.imageAcquiredSemaphore, VK_NULL_HANDLE, &m_swapchain->acquiredImageIndex);
	ENGINE_ASSERT(result == VK_SUCCESS);

	VkImageMemoryBarrier transitionToColorAttachment = {};
	transitionToColorAttachment.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	transitionToColorAttachment.srcAccessMask = VK_ACCESS_NONE;
	transitionToColorAttachment.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	transitionToColorAttachment.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;	// oldLayout as undefined as we don't need to preserve image content
	transitionToColorAttachment.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	transitionToColorAttachment.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToColorAttachment.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToColorAttachment.image = m_swapchain->images[m_swapchain->acquiredImageIndex];
	transitionToColorAttachment.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	transitionToColorAttachment.subresourceRange.baseMipLevel = 0;
	transitionToColorAttachment.subresourceRange.levelCount = 1;
	transitionToColorAttachment.subresourceRange.baseArrayLayer = 0;
	transitionToColorAttachment.subresourceRange.layerCount = 1;
	vkCmdPipelineBarrier(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE, 1, &transitionToColorAttachment);
}

void VulkanRenderBackend::presentSwapchainImage()
{
	Frame& frame = getCurrentFrame();

	VkPresentInfoKHR presentInfo = {};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &frame.queueSubmitSemaphore;
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &m_swapchain->swapchain;
	presentInfo.pImageIndices = &m_swapchain->acquiredImageIndex;

	VkResult result = vkQueuePresentKHR(m_vulkanContext.queue[QueueFamily::GRAPHICS], &presentInfo);

	/* Swapchain images no longer match native surface properties */
	if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		/* Need to recreate the swapchain images */
		vkDeviceWaitIdle(m_vulkanContext.device);
		createSwapchain(*prevSwapchain.get(), nullptr);
	}
}

void VulkanRenderBackend::beginRenderPass(std::span<RenderPassAttachment> attachments)
{
	uint32_t numColorAttachments = 0;
	std::array<VkRenderingAttachmentInfo, 8> colorAttachments;
	bool hasDepthAttachment = false;
	VkRenderingAttachmentInfo depthAttachment;
	bool hasStencilAttachment = false;
	VkRenderingAttachmentInfo stencilAttachment;

	VkRenderingInfo renderingInfo = {};
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderingInfo.flags = 0;
	renderingInfo.renderArea.offset.x = renderingInfo.renderArea.offset.y = 0;

	for (RenderPassAttachment& attachment : attachments)
	{
		VkRenderingAttachmentInfo attachmentInfo = {};
		attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		attachmentInfo.imageView = m_textureManager.getRefToConstResource(attachment.texture.gfxApiResourceHandle).imageView;
		attachmentInfo.loadOp = ConvertLoadOp(attachment.loadOp);
		attachmentInfo.storeOp = ConvertStoreOp(attachment.storeOp);

		if (attachment.type == RenderPassAttachment::Type::COLOR_ATTACHMENT)
		{
			attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

			attachmentInfo.clearValue.color.float32[0] = ((RenderPassColorAttachment)attachment).clearValue[0];
			attachmentInfo.clearValue.color.float32[1] = ((RenderPassColorAttachment)attachment).clearValue[1];
			attachmentInfo.clearValue.color.float32[2] = ((RenderPassColorAttachment)attachment).clearValue[2];
			attachmentInfo.clearValue.color.float32[3] = ((RenderPassColorAttachment)attachment).clearValue[3];

			colorAttachments[numColorAttachments++] = attachmentInfo;
		}
		else if (attachment.type == RenderPassAttachment::Type::DEPTH_STENCIL_ATTACHMENT)
		{
			depthAttachment = attachmentInfo;
			stencilAttachment = attachmentInfo;

			depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
			depthAttachment.clearValue.depthStencil.depth = ((RenderPassDepthStencilAttachment)attachment).depthClearValue;
			hasDepthAttachment = true;

			stencilAttachment.imageLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL;
			stencilAttachment.clearValue.depthStencil.stencil = ((RenderPassDepthStencilAttachment)attachment).stencilClearValue;
			hasStencilAttachment = true;
		}

		renderingInfo.renderArea.extent.width = std::max(renderingInfo.renderArea.extent.width, attachment.texture.desc.width);
		renderingInfo.renderArea.extent.height = std::max(renderingInfo.renderArea.extent.height, attachment.texture.desc.height);
	}

	renderingInfo.layerCount = 1;
	renderingInfo.viewMask = 0;
	renderingInfo.colorAttachmentCount = numColorAttachments;
	renderingInfo.pColorAttachments = colorAttachments.data();
	renderingInfo.pDepthAttachment = hasDepthAttachment ? &depthAttachment : VK_NULL_HANDLE;
	renderingInfo.pStencilAttachment = hasStencilAttachment ? &stencilAttachment : VK_NULL_HANDLE;

	vkCmdBeginRendering(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], &renderingInfo);
}

void VulkanRenderBackend::beginRenderPassSwapchain()
{
	m_isRenderingToSwapchain = true;

	acquireNextSwapchainImage();

	VkRenderingInfo renderingInfo = {};
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderingInfo.renderArea.offset.x = 0;
	renderingInfo.renderArea.offset.y = 0;
	renderingInfo.renderArea.extent.width = m_swapchain->width;
	renderingInfo.renderArea.extent.height = m_swapchain->height;
	renderingInfo.layerCount = 1;
	renderingInfo.viewMask = 0;

	VkRenderingAttachmentInfo attachmentInfo = {};
	attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	attachmentInfo.imageView = m_swapchain->imageViews[m_swapchain->acquiredImageIndex];
	attachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	attachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	attachmentInfo.clearValue.color.float32[0] = 1.0f;
	attachmentInfo.clearValue.color.float32[1] = 1.0f;
	attachmentInfo.clearValue.color.float32[2] = 1.0f;
	attachmentInfo.clearValue.color.float32[3] = 1.0f;

	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &attachmentInfo;

	vkCmdBeginRendering(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], &renderingInfo);
}

void VulkanRenderBackend::endRenderPass()
{
	vkCmdEndRendering(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS]);
}

void VulkanRenderBackend::addImageMemoryBarrier(CommandBuffer& cmdBuffer, Texture& texture, ImageLayout newImageLayout)
{
	VkImageLayout oldLayout = ConvertImageLayout(texture.desc.imageLayout);
	VkImageLayout newLayout = ConvertImageLayout(newImageLayout);

	if (oldLayout == newLayout)
	{
		return;
	}

	/* https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples */

	VulkanTexture& vkTexture = m_textureManager.getRefToResource(texture.gfxApiResourceHandle);

	VkImageMemoryBarrier barrier = {};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.pNext = VK_NULL_HANDLE;
	barrier.srcAccessMask = GetAccessTypeFromLayout(oldLayout);
	barrier.dstAccessMask = GetAccessTypeFromLayout(newLayout);
	barrier.oldLayout = oldLayout;
	barrier.newLayout = newLayout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = vkTexture.image;
	barrier.subresourceRange.aspectMask = ConvertImageAspect(texture.desc.imageAspect);
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;

	VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);
	vkCmdPipelineBarrier(*pVkCmdBuffer, GetPipelineStageFromLayout(oldLayout), GetPipelineStageFromLayout(newLayout), 0, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE, 1, &barrier);
}

void VulkanRenderBackend::waitIdleGPU()
{
	ENGINE_ASSERT(m_vulkanContext.device);
	VkResult result = vkDeviceWaitIdle(m_vulkanContext.device);
	ENGINE_ASSERT(VK_SUCCESS == result);
}

void VulkanRenderBackend::draw(uint32_t vertexCount, uint32_t firstVertex)
{
	vkCmdDraw(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], vertexCount, 1, firstVertex, 0);
}

void VulkanRenderBackend::drawIndexed(uint32_t indexCount, uint32_t firstIndex)
{
	vkCmdDrawIndexed(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], indexCount, 1, firstIndex, 0, 0);
}

bool VulkanRenderBackend::createGraphicsPipeline(GraphicsPipeline& graphicsPipeline, const RenderPassDesc& renderPass)
{
	ResourceHandle graphicsPipelineHandle = m_graphicsPipelineManager.add(VulkanGraphicsPipeline());
	VulkanGraphicsPipeline& vkGraphicsPipeline = m_graphicsPipelineManager.getRefToResource(graphicsPipelineHandle);

	VkGraphicsPipelineCreateInfo pipelineCreateInfo = {};

	if (graphicsPipeline.desc.VS != nullptr)
	{
		vkGraphicsPipeline.stages.push_back(m_shaderManager.getRefToConstResource(graphicsPipeline.desc.VS->gfxApiResourceHandle).stageInfo);
		pipelineCreateInfo.stageCount++;
	}

	if (graphicsPipeline.desc.FS != nullptr)
	{
		vkGraphicsPipeline.stages.push_back(m_shaderManager.getRefToConstResource(graphicsPipeline.desc.FS->gfxApiResourceHandle).stageInfo);
		pipelineCreateInfo.stageCount++;
	}

	/* Render pass (Dynamic rendering) */
	VkPipelineRenderingCreateInfo dynamicRenderPassInfo = {};
	std::vector<VkFormat> colorFormats;
	for (const Format& format : renderPass.colorFormats)
	{
		colorFormats.push_back(ConvertFormat(format));
	}

	dynamicRenderPassInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	dynamicRenderPassInfo.viewMask = 0;
	dynamicRenderPassInfo.colorAttachmentCount = (uint32_t)colorFormats.size();
	dynamicRenderPassInfo.pColorAttachmentFormats = colorFormats.data();

	if (nullptr != renderPass.depthStencilFormat)
	{
		const Format engineFormat = *renderPass.depthStencilFormat;
		const VkFormat format = ConvertFormat(*renderPass.depthStencilFormat);

		if (formatSupportsDepth(engineFormat))
		{
			dynamicRenderPassInfo.depthAttachmentFormat = format;
		}

		if (formatSupportsStencil(engineFormat))
		{
			dynamicRenderPassInfo.stencilAttachmentFormat = format;
		}
	}
	pipelineCreateInfo.pNext = &dynamicRenderPassInfo;


	/* Pipeline stages */
	pipelineCreateInfo.pStages = vkGraphicsPipeline.stages.data();

	{
		// Input Assembly state
		vkGraphicsPipeline.inputAssemblyState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
			.topology = ConvertPrimitiveTopology(graphicsPipeline.desc.primitiveTopology),
			.primitiveRestartEnable = VK_FALSE,
		};
		pipelineCreateInfo.pInputAssemblyState = &vkGraphicsPipeline.inputAssemblyState;
	}

	
	// Vertex Input state
	std::vector<VkVertexInputBindingDescription> vertexBindingDescriptions(graphicsPipeline.desc.vertexInputState.numBindings);
	std::vector<VkVertexInputAttributeDescription> vertexAttributeDescriptions(graphicsPipeline.desc.vertexInputState.numAttributes);

	for (size_t i = 0; i < vertexBindingDescriptions.size(); i++)
	{
		const VertexInputBindingDesc& bindingDesc = graphicsPipeline.desc.vertexInputState.vertexBindings[i];
		vertexBindingDescriptions[i].binding = bindingDesc.index;
		vertexBindingDescriptions[i].inputRate = (VkVertexInputRate)bindingDesc.inputRate;
		vertexBindingDescriptions[i].stride = bindingDesc.stride;
	}

	for (size_t i = 0; i < vertexAttributeDescriptions.size(); i++)
	{
		const VertexInputAttributeDesc& attributeDesc = graphicsPipeline.desc.vertexInputState.vertexAttributes[i];
		vertexAttributeDescriptions[i].binding = attributeDesc.bindingIndex;
		vertexAttributeDescriptions[i].format = ConvertFormat(attributeDesc.format);
		vertexAttributeDescriptions[i].location = attributeDesc.location;
		vertexAttributeDescriptions[i].offset = attributeDesc.offset;
	}


	vkGraphicsPipeline.vertexInputState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = graphicsPipeline.desc.vertexInputState.numBindings,
		.pVertexBindingDescriptions = vertexBindingDescriptions.data(),
		.vertexAttributeDescriptionCount = graphicsPipeline.desc.vertexInputState.numAttributes,
		.pVertexAttributeDescriptions = vertexAttributeDescriptions.data(),
	};
	pipelineCreateInfo.pVertexInputState = &vkGraphicsPipeline.vertexInputState;
	

	{
		// Tessellation state (Unused)
		//vkGraphicsPipeline.tessellationState = {};
		//vkGraphicsPipeline.tessellationState.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;
		//pipelineCreateInfo.pTessellationState = &vkGraphicsPipeline.tessellationState;
	}

	{
		// Viewport state (Unused static state : viewport/scissor is dynamic state by default)

		//VkViewport viewport = {};
		//VkRect2D scissor = {};
		//vkGraphicsPipeline.viewportState = 
		//{
		//	.viewportCount = 1,
		//	.pViewports = &viewport,
		//	.scissorCount = 1,
		//	.pScissors = &scissor,
		//};
		//vkGraphicsPipeline.viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		//vkGraphicsPipeline.viewportState.flags = 0;
		//vkGraphicsPipeline.viewportState.viewportCount = 1;
		//vkGraphicsPipeline.viewportState.scissorCount;
		//vkGraphicsPipeline.viewportState.pScissors;
		//pipelineCreateInfo.pViewportState = &vkGraphicsPipeline.viewportState;
	}

	{
		// Rasterization state
		vkGraphicsPipeline.rasterizationState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
			.flags = 0, // Unused as of Vulkan 1.3 https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineRasterizationStateCreateFlags.html
			.depthClampEnable = graphicsPipeline.desc.rasterizationState.depthBiasClamp > 0.0f ? VK_TRUE : VK_FALSE,
			.rasterizerDiscardEnable = VK_FALSE,
			.polygonMode = ConvertFillMode(graphicsPipeline.desc.rasterizationState.fillMode),
			.cullMode = ConvertCullMode(graphicsPipeline.desc.rasterizationState.cullMode),
			.frontFace = ConvertFrontFace(graphicsPipeline.desc.rasterizationState.frontFace),
			.depthBiasEnable = graphicsPipeline.desc.rasterizationState.depthBias > 0.0f ? VK_TRUE : VK_FALSE,
			.depthBiasConstantFactor = graphicsPipeline.desc.rasterizationState.depthBias,
			.depthBiasClamp = graphicsPipeline.desc.rasterizationState.depthBiasClamp,
			.depthBiasSlopeFactor = graphicsPipeline.desc.rasterizationState.depthBiasSlopeFactor,
			.lineWidth = 1.0f,
		};
		pipelineCreateInfo.pRasterizationState = &vkGraphicsPipeline.rasterizationState;
	}

	{
		// Multisample state
		vkGraphicsPipeline.multisampleState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
			.flags = 0,
			.rasterizationSamples = static_cast<VkSampleCountFlagBits>(graphicsPipeline.desc.multisampleState.rasterizationSampleCount),
			.sampleShadingEnable = VK_FALSE,
			.minSampleShading = 0.0f,
			.pSampleMask = &graphicsPipeline.desc.multisampleState.sampleMask,
			.alphaToCoverageEnable = graphicsPipeline.desc.multisampleState.enableAlphaToCoverage,
			.alphaToOneEnable = VK_FALSE,
		};
		pipelineCreateInfo.pMultisampleState = &vkGraphicsPipeline.multisampleState;
	}

	{
		// Depth/Stencil state
		vkGraphicsPipeline.depthStencilState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
			.flags = 0,
			.depthTestEnable = graphicsPipeline.desc.depthStencilState.enableDepthTest,
			.depthWriteEnable = graphicsPipeline.desc.depthStencilState.enableDepthWrite,
			.depthCompareOp = ConvertCompareOp(graphicsPipeline.desc.depthStencilState.depthCompareOp),
			.depthBoundsTestEnable = graphicsPipeline.desc.depthStencilState.enableDepthBoundsTest,
			.stencilTestEnable = graphicsPipeline.desc.depthStencilState.enableStencilTest,
			.front = ConvertStencilOpState(graphicsPipeline.desc.depthStencilState.frontFace),
			.back = ConvertStencilOpState(graphicsPipeline.desc.depthStencilState.backFace),
			.minDepthBounds = 0.0f,
			.maxDepthBounds = 1.0f,
		};
		pipelineCreateInfo.pDepthStencilState = &vkGraphicsPipeline.depthStencilState;
	}

	{
		// Color blend state
		VkPipelineColorBlendAttachmentState colorBlendAttachmentStates[MAX_COLOR_ATTACHMENTS_RENDER_PASS];
		for (size_t i = 0; i < renderPass.colorFormats.size(); i++)
		{
			colorBlendAttachmentStates[i] = ConvertColorBlendAttachmentDesc(graphicsPipeline.desc.colorBlendState.attachments[i]);
		}

		vkGraphicsPipeline.colorBlendState = 
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
			.logicOpEnable = graphicsPipeline.desc.colorBlendState.enableLogicOp,
			.logicOp = ConvertLogicOp(graphicsPipeline.desc.colorBlendState.logicOp),
			.attachmentCount = (uint32_t)renderPass.colorFormats.size(),
			.pAttachments = colorBlendAttachmentStates,
		};
		vkGraphicsPipeline.colorBlendState.blendConstants[0] = 1.0f;
		vkGraphicsPipeline.colorBlendState.blendConstants[1] = 1.0f;
		vkGraphicsPipeline.colorBlendState.blendConstants[2] = 1.0f;
		vkGraphicsPipeline.colorBlendState.blendConstants[3] = 1.0f;
	}
	pipelineCreateInfo.pColorBlendState = &vkGraphicsPipeline.colorBlendState;
	
	{
		// Dynamic state
		vkGraphicsPipeline.dynamicState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
			.dynamicStateCount = (uint32_t)vkGraphicsPipeline.enabledDynamicStates.size(),
			.pDynamicStates = vkGraphicsPipeline.enabledDynamicStates.data(),
		};
	}

	pipelineCreateInfo.pDynamicState = &vkGraphicsPipeline.dynamicState;

	ENGINE_ASSERT(VK_SUCCESS == vkCreateGraphicsPipelines(m_vulkanContext.device, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &vkGraphicsPipeline.pipeline));

	graphicsPipeline.gfxApiResourceHandle = graphicsPipelineHandle;

	return true;
}

void VulkanRenderBackend::setViewports(uint32_t viewportCount, ViewportDesc viewportDescs[MAX_VIEWPORTS])
{
	ENGINE_ASSERT(viewportCount <= MAX_VIEWPORTS);
	VkViewport viewports[MAX_VIEWPORTS];
	for (uint32_t i = 0; i < viewportCount; i++)
	{
		viewports[i].x = viewportDescs[i].topLeft;
		viewports[i].y = viewportDescs[i].topRight;
		viewports[i].width = viewportDescs[i].width;
		viewports[i].height = viewportDescs[i].height;
		viewports[i].minDepth = viewportDescs[i].minDepth;
		viewports[i].maxDepth = viewportDescs[i].maxDepth;
	}
	vkCmdSetViewport(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], 0, viewportCount, viewports);
}

void VulkanRenderBackend::setScissors(uint32_t scissorCount, Rect scissorDescs[MAX_SCISSORS])
{
	ENGINE_ASSERT(scissorCount <= MAX_SCISSORS);
	VkRect2D scissors[MAX_SCISSORS];
	for (uint32_t i = 0; i < scissorCount; i++)
	{
		scissors[i].offset.x = scissorDescs[i].xOffset;
		scissors[i].offset.y = scissorDescs[i].yOffset;
		scissors[i].extent.width = scissorDescs[i].width;
		scissors[i].extent.height = scissorDescs[i].height;
	}
	vkCmdSetScissor(getCurrentFrame().cmdBuffer[QueueFamily::GRAPHICS], 0, scissorCount, scissors);
}

VulkanContext VulkanRenderBackend::getVulkanContext()
{
	ENGINE_ASSERT(isVulkanContextCreated);
	return m_vulkanContext;
}

/* Debug messenger */
#ifdef ENGINE_DEBUG_BUILD
VKAPI_ATTR VkBool32 VKAPI_CALL vulkanDebugLayerMessageCallback(
	VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
	VkDebugUtilsMessageTypeFlagsEXT messageType,
	const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
	void* user_data)
{
	if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
	{
		LOG_WARN("{}", callbackData->pMessage);
	}
	else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
	{
		LOG_ERROR("{}", callbackData->pMessage);
	}
	else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT)
	{
		LOG_INFO("{}", callbackData->pMessage);
	}
	else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT)
	{
		LOG_TRACE("{}", callbackData->pMessage);
	}

	return VK_FALSE;
}
#endif // ENGINE_DEBUG_BUILD

bool VulkanRenderBackend::createVulkanContext()
{
	VkResult result = VK_SUCCESS;

	/* VkInstance */
	VkApplicationInfo applicationInfo =
	{
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pNext = VK_NULL_HANDLE,
		.pApplicationName = "",
		.applicationVersion = 0,
		.pEngineName = "",
		.engineVersion = 0,
		.apiVersion = m_vulkanContext.VK_API_VERSION,
	};

	std::vector<const char*> instanceLayers;
	std::vector<const char*> instanceExtensions;

	bool success = m_vulkanContext.setInstanceExtensionsAndLayers(instanceLayers, instanceExtensions);
	ENGINE_ASSERT(success);

	VkInstanceCreateInfo instanceCreateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pApplicationInfo = &applicationInfo,
		.enabledLayerCount = (uint32_t)instanceLayers.size(),
		.ppEnabledLayerNames = instanceLayers.data(),
		.enabledExtensionCount = (uint32_t)instanceExtensions.size(),
		.ppEnabledExtensionNames = instanceExtensions.data(),
	};

#ifdef ENGINE_DEBUG_BUILD
	VkDebugUtilsMessengerCreateInfoEXT debugUtilsCreateInfo = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
	debugUtilsCreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
	debugUtilsCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
	debugUtilsCreateInfo.pfnUserCallback = vulkanDebugLayerMessageCallback;
	instanceCreateInfo.pNext = &debugUtilsCreateInfo;
#endif // ENGINE_DEBUG_BUILD

	result = vkCreateInstance(&instanceCreateInfo, nullptr, &m_vulkanContext.instance);
	ENGINE_ASSERT(result == VK_SUCCESS);

	/* VkPhysicalDevice */
	std::unordered_set<std::string> supportedPhysicalDeviceExtensions;
	std::vector<const char*> physicalDeviceExtensions;
	uint32_t physicalDeviceCount = 1;
	result = vkEnumeratePhysicalDevices(m_vulkanContext.instance, &physicalDeviceCount, &m_vulkanContext.physicalDevice);
	ENGINE_ASSERT(result == VK_SUCCESS || result == VK_INCOMPLETE);

	/* Properties, Extensions */
	vkGetPhysicalDeviceProperties(m_vulkanContext.physicalDevice, &m_vulkanContext.physicalDeviceProperties);
	m_vulkanContext.limits = m_vulkanContext.physicalDeviceProperties.limits;
	vkGetPhysicalDeviceMemoryProperties(m_vulkanContext.physicalDevice, &m_vulkanContext.physicalDeviceMemoryProperties);

	/* Extensions */
	uint32_t supportedExtensionsCount = 0;
	vkEnumerateDeviceExtensionProperties(m_vulkanContext.physicalDevice, nullptr, &supportedExtensionsCount, nullptr);
	std::vector<VkExtensionProperties> supportedExtensionsProperties(supportedExtensionsCount);

	if (vkEnumerateDeviceExtensionProperties(m_vulkanContext.physicalDevice, nullptr, &supportedExtensionsCount, &supportedExtensionsProperties.front()) == VK_SUCCESS)
	{
		for (VkExtensionProperties& extProp : supportedExtensionsProperties)
		{
			supportedPhysicalDeviceExtensions.insert(extProp.extensionName);
		}
	}

	m_vulkanContext.setPhysicalDeviceExtensions(supportedPhysicalDeviceExtensions, physicalDeviceExtensions);

	/* Features */
	m_vulkanContext.physicalDeviceFeatures = {};
	m_vulkanContext.physicalDeviceFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	vkGetPhysicalDeviceFeatures2(m_vulkanContext.physicalDevice, &m_vulkanContext.physicalDeviceFeatures);

	VkPhysicalDeviceDescriptorIndexingFeaturesEXT descriptorIndexingFeature = {};
	VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRenderingFeature = {};
	VkPhysicalDeviceMultiviewFeaturesKHR multiviewFeature = {};
	VkPhysicalDeviceDepthClampZeroOneFeaturesEXT depthClampFeature = {};
	VkPhysicalDeviceSynchronization2Features sync2Feature = {};
	VkPhysicalDeviceExtendedDynamicState3FeaturesEXT dynamicState3Feature = {};

	/* Descriptor indexing */
	descriptorIndexingFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT;
	descriptorIndexingFeature.pNext = &dynamicRenderingFeature;
	descriptorIndexingFeature.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
	descriptorIndexingFeature.descriptorBindingPartiallyBound = VK_TRUE;
	descriptorIndexingFeature.runtimeDescriptorArray = VK_TRUE;
	descriptorIndexingFeature.descriptorBindingVariableDescriptorCount = VK_TRUE;

	/* Dynamic rendering */
	dynamicRenderingFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
	dynamicRenderingFeature.pNext = &multiviewFeature;
	dynamicRenderingFeature.dynamicRendering = VK_TRUE;

	/* Multiview */
	multiviewFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES_KHR;
	multiviewFeature.pNext = &sync2Feature;
	multiviewFeature.multiview = VK_TRUE;

	/* Synchronization 2 */
	sync2Feature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES;
	sync2Feature.pNext = VK_NULL_HANDLE;
	sync2Feature.synchronization2 = VK_TRUE;

	/* Depth clamp */
	if (m_vulkanContext.physicalDeviceFeatures.features.depthClamp == VK_TRUE)
	{
		depthClampFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_EXT;
		depthClampFeature.pNext = VK_NULL_HANDLE;
		depthClampFeature.depthClampZeroOne = VK_TRUE;
		sync2Feature.pNext = &depthClampFeature;
	}

	m_vulkanContext.physicalDeviceFeatures.pNext = &descriptorIndexingFeature;

	/* VkDevice, VkQueue */
	uint32_t queueFamilyCount = 0;
	std::vector<VkQueueFamilyProperties> queueFamilyProperties;
	vkGetPhysicalDeviceQueueFamilyProperties(m_vulkanContext.physicalDevice, &queueFamilyCount, nullptr);
	queueFamilyProperties.resize(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(m_vulkanContext.physicalDevice, &queueFamilyCount, queueFamilyProperties.data());

	int32_t queueIndex = m_vulkanContext.getQueueFamilyIndex(VK_QUEUE_GRAPHICS_BIT, queueFamilyProperties);
	ENGINE_ASSERT(queueIndex != -1);
	m_vulkanContext.queueFamilyIndices[QueueFamily::GRAPHICS] = queueIndex;

	queueIndex = m_vulkanContext.getQueueFamilyIndex(VK_QUEUE_COMPUTE_BIT, queueFamilyProperties);
	ENGINE_ASSERT(queueIndex != -1);
	m_vulkanContext.queueFamilyIndices[QueueFamily::COMPUTE] = queueIndex;

	queueIndex = m_vulkanContext.getQueueFamilyIndex(VK_QUEUE_TRANSFER_BIT, queueFamilyProperties);
	ENGINE_ASSERT(queueIndex != -1);
	m_vulkanContext.queueFamilyIndices[QueueFamily::TRANSFER] = queueIndex;

	VkDeviceQueueCreateInfo queueCreateInfo[QueueFamily::COUNT] = {};
	for (int i = 0; i < QueueFamily::COUNT; i++)
	{
		queueCreateInfo[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo[i].pQueuePriorities = &m_vulkanContext.defaultQueuePriority;
		queueCreateInfo[i].queueCount = 1u;
		queueCreateInfo[i].queueFamilyIndex = m_vulkanContext.queueFamilyIndices[i];
	}

	VkDeviceCreateInfo deviceCreateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &m_vulkanContext.physicalDeviceFeatures,
		.flags = 0,
		.queueCreateInfoCount = QueueFamily::COUNT,
		.pQueueCreateInfos = queueCreateInfo,
		.enabledExtensionCount = (uint32_t)physicalDeviceExtensions.size(),
		.ppEnabledExtensionNames = physicalDeviceExtensions.data(),
		.pEnabledFeatures = nullptr,
	};

	result = vkCreateDevice(m_vulkanContext.physicalDevice, &deviceCreateInfo, nullptr, &m_vulkanContext.device);
	ENGINE_ASSERT(result == VK_SUCCESS);

	if (result == VK_SUCCESS)
	{
		vkGetDeviceQueue(m_vulkanContext.device, m_vulkanContext.queueFamilyIndices[QueueFamily::GRAPHICS], 0, &m_vulkanContext.queue[QueueFamily::GRAPHICS]);
		vkGetDeviceQueue(m_vulkanContext.device, m_vulkanContext.queueFamilyIndices[QueueFamily::COMPUTE], 0, &m_vulkanContext.queue[QueueFamily::COMPUTE]);
		vkGetDeviceQueue(m_vulkanContext.device, m_vulkanContext.queueFamilyIndices[QueueFamily::TRANSFER], 0, &m_vulkanContext.queue[QueueFamily::TRANSFER]);
	}

	m_vulkanContext.loadFunctionPointers();

#ifdef ENGINE_DEBUG_BUILD
	result = m_vulkanContext.fpCreateDebugUtilsMessengerEXT(m_vulkanContext.instance, &debugUtilsCreateInfo, nullptr, &m_vulkanContext.debugUtilsMessenger);
#endif

	return result == VK_SUCCESS;
}

void VulkanRenderBackend::createSingleUseCmdBuffers()
{
	for (int queueIndex = 0; queueIndex < QueueFamily::COUNT; queueIndex++)
	{
		VkCommandPoolCreateInfo poolCreateInfo = {};
		poolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolCreateInfo.queueFamilyIndex = queueIndex;
		poolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		VkResult result = vkCreateCommandPool(m_vulkanContext.device, &poolCreateInfo, nullptr, &singleUseCmdBufferPool[queueIndex]);
		ENGINE_ASSERT(VK_SUCCESS == result);
		pushToDeletionQueue([=]() { vkDestroyCommandPool(m_vulkanContext.device, singleUseCmdBufferPool[queueIndex], nullptr); });

		VkCommandBufferAllocateInfo allocInfo = {};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = 1;
		allocInfo.commandPool = singleUseCmdBufferPool[queueIndex];
		result = vkAllocateCommandBuffers(m_vulkanContext.device, &allocInfo, &singleUseCmdBuffer[queueIndex]);
		ENGINE_ASSERT(VK_SUCCESS == result);
	}
}

void VulkanRenderBackend::beginSingleUseCommandBuffer(CommandBuffer& cmdBuffer, QueueFamily queueFamily)
{
	VkCommandBufferBeginInfo beginInfo = {};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

	cmdBuffer.gfxApiObjectPtr = &singleUseCmdBuffer[queueFamily];

	ENGINE_ASSERT(VK_SUCCESS == vkBeginCommandBuffer(singleUseCmdBuffer[queueFamily], &beginInfo));
}

void VulkanRenderBackend::submitSingleUseCommandBuffer(CommandBuffer cmdBuffer, QueueFamily queueFamily)
{
	VkCommandBuffer& vkCmdBuffer = *static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);

	VkSubmitInfo submitInfo = {};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &vkCmdBuffer;
	submitInfo.signalSemaphoreCount = 0;
	submitInfo.pSignalSemaphores = VK_NULL_HANDLE;
	submitInfo.waitSemaphoreCount = 0;
	submitInfo.pWaitSemaphores = VK_NULL_HANDLE;

	vkEndCommandBuffer(vkCmdBuffer);
	vkQueueSubmit(m_vulkanContext.getQueue(queueFamily), 1, &submitInfo, VK_NULL_HANDLE);
}

bool VulkanRenderBackend::createVulkanFrames()
{
	for (uint32_t i = 0; i < NUM_FRAMES_IN_FLIGHT; i++)
	{
		Frame& frame = m_frames[i];

		for (int queueIndex = 0; queueIndex < QueueFamily::COUNT; queueIndex++)
		{
			if (frame.cmdBuffer[queueIndex] == VK_NULL_HANDLE)
			{
				// One command pool per queue family, per frame
				VkCommandPoolCreateInfo poolCreateInfo = {};
				poolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
				poolCreateInfo.queueFamilyIndex = queueIndex;
				poolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
				VkResult result = vkCreateCommandPool(m_vulkanContext.device, &poolCreateInfo, nullptr, &frame.cmdPool[queueIndex]);
				ENGINE_ASSERT(VK_SUCCESS == result);
				pushToDeletionQueue([=]() { vkDestroyCommandPool(m_vulkanContext.device, frame.cmdPool[queueIndex], nullptr); });

				// One command buffer per queue family, per frame
				VkCommandBufferAllocateInfo allocInfo = {};
				allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
				allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
				allocInfo.commandBufferCount = 1;
				allocInfo.commandPool = frame.cmdPool[queueIndex];
				result = vkAllocateCommandBuffers(m_vulkanContext.device, &allocInfo, &frame.cmdBuffer[queueIndex]);
				ENGINE_ASSERT(VK_SUCCESS == result);
			}

			if (frame.cmdBufferCompletedExecutionFence[queueIndex] == VK_NULL_HANDLE)
			{
				VkFenceCreateInfo fenceInfo = {};
				fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
				fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
				VkResult result = vkCreateFence(m_vulkanContext.device, &fenceInfo, nullptr, &frame.cmdBufferCompletedExecutionFence[queueIndex]);
				ENGINE_ASSERT(result == VK_SUCCESS);
				pushToDeletionQueue([=]() { vkDestroyFence(m_vulkanContext.device, frame.cmdBufferCompletedExecutionFence[queueIndex], nullptr); });
			}

			if (frame.queueSubmitSemaphore == VK_NULL_HANDLE)
			{
				VkSemaphoreCreateInfo semaphoreInfo = {};
				semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
				VkResult result = vkCreateSemaphore(m_vulkanContext.device, &semaphoreInfo, nullptr, &frame.queueSubmitSemaphore);
				ENGINE_ASSERT(result == VK_SUCCESS);
				pushToDeletionQueue([=]() { vkDestroySemaphore(m_vulkanContext.device, frame.queueSubmitSemaphore, nullptr); });
			}
		}
	}

	return true;
}

VulkanRenderBackend::~VulkanRenderBackend()
{

}

#endif ENGINE_PLATFORM_VULKAN // ENGINE_PLATFORM_VULKAN
