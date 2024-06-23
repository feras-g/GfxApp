#ifdef ENGINE_PLATFORM_VULKAN

#include "VulkanRenderBackend.h"

bool VulkanRenderBackend::init()
{
	debugName = "Vulkan";
	bool result = createVulkanRenderDevice();
	result = createVulkanFrames();
    return result;
}

void VulkanRenderBackend::cleanup()
{
	vkDeviceWaitIdle(m_renderDevice.device);
	vkDestroySwapchainKHR(m_renderDevice.device, m_swapchain->swapchain, nullptr);
	for (uint32_t i = 0; i < m_swapchain->images.size(); i++)
	{
		vkDestroyImageView(m_renderDevice.device, m_swapchain->imageViews[i], nullptr);
	}

	vkDestroySurfaceKHR(m_renderDevice.instance, m_swapchain->surface, nullptr);
	m_deletionQueue.execute();
	vkDestroyDevice(m_renderDevice.device, nullptr);

#ifdef ENGINE_DEBUG_BUILD
	// Destroy the callback after destroying device to still catch device validation errors during device destruction
	m_renderDevice.fpDestroyDebugUtilsMessengerEXT(m_renderDevice.instance, m_debugUtilsMessenger, nullptr);
#endif // ENGINE_DEBUG_BUILD
	vkDestroyInstance(m_renderDevice.instance, nullptr);
}

bool VulkanRenderBackend::createSwapchain(Swapchain* swapchain, WindowHandle window)
{
	m_swapchain = std::make_unique<VulkanSwapchain>();

	if (createVulkanSwapchain(swapchain, m_swapchain.get(), window) == false)
	{
		return false;
	}

    return true;
}

bool VulkanRenderBackend::createTexture(Texture& texture)
{
	VkImage image = VK_NULL_HANDLE;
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

	if (!!(texture.desc.imageUsage & TextureDesc::Usage::COLOR_ATTACHMENT))
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	}
	if (!!(texture.desc.imageUsage & TextureDesc::Usage::DEPTH_STENCIL_ATTACHMENT))
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	}
	if (!!(texture.desc.imageUsage & TextureDesc::Usage::SAMPLED))
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
	}
	if (!!(texture.desc.imageUsage & TextureDesc::Usage::STORAGE))
	{
		imageCreateInfo.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
	}

	imageCreateInfo.sharingMode = m_renderDevice.queueFamilyIndices.size() ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE;
	imageCreateInfo.queueFamilyIndexCount = (uint32_t)m_renderDevice.queueFamilyIndices.size();
	imageCreateInfo.pQueueFamilyIndices = m_renderDevice.queueFamilyIndices.data();
	imageCreateInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	VkResult result = vkCreateImage(m_renderDevice.device, &imageCreateInfo, nullptr, &image);
	ENGINE_ASSERT(VK_SUCCESS == result);

	std::unique_ptr<VulkanTexture> vulkanTexture = std::make_unique<VulkanTexture>();
	vulkanTexture->image = image;
	texture.gfxApiObject = vulkanTexture.get();
	m_textures.push_back(std::move(vulkanTexture));

	return true;
}

CommandBuffer VulkanRenderBackend::beginCommandBuffer(QueueFamily queueFamily)
{
	ENGINE_ASSERT(queueFamily < QueueFamily::COUNT);

	Frame& frame = getCurrentFrame();

	/* Make sure the next command buffer to be recorded is available */
	VkResult result = vkWaitForFences(m_renderDevice.device, 1, &frame.cmdBufferCompletedExecutionFence[queueFamily], VK_TRUE, UINT64_MAX);
	ENGINE_ASSERT(VK_SUCCESS == result);
	/* Fence must be in an unsignaled state */
	result = vkResetFences(m_renderDevice.device, 1, &frame.cmdBufferCompletedExecutionFence[queueFamily]);
	ENGINE_ASSERT(VK_SUCCESS == result);

	VkCommandBufferBeginInfo beginInfo = {};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	result = vkBeginCommandBuffer(frame.cmdBuffer[queueFamily], &beginInfo);
	ENGINE_ASSERT(VK_SUCCESS == result);

	CommandBuffer cmdBuffer;
	cmdBuffer.gfxApiObject = &frame.cmdBuffer[queueFamily];

	return cmdBuffer;
}

void VulkanRenderBackend::submitCommandBuffer(QueueFamily queueFamily)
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

	vkQueueSubmit(m_renderDevice.queue[queueFamily], 1, &submitInfo, frame.cmdBufferCompletedExecutionFence[queueFamily]);

	if (m_isRenderingToSwapchain)
	{
		presentSwapchainImage();
	}

	m_frameIndex = (m_frameIndex + 1) % NUM_FRAMES_IN_FLIGHT;
}

void VulkanRenderBackend::acquireNextSwapchainImage()
{
	Frame& frame = getCurrentFrame();
	
	VkResult result = vkAcquireNextImageKHR(m_renderDevice.device, m_swapchain->swapchain, UINT64_MAX, frame.imageAcquiredSemaphore, VK_NULL_HANDLE, &m_swapchain->acquiredImageIndex);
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

	VkResult result = vkQueuePresentKHR(m_renderDevice.queue[QueueFamily::GRAPHICS], &presentInfo);

	/* Swapchain images no longer match native surface properties */
	if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		/* Need to recreate the swapchain images */
		vkDeviceWaitIdle(m_renderDevice.device);
		createVulkanSwapchain(genericSwapchain.get(), m_swapchain.get(), nullptr);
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
		attachmentInfo.imageView = static_cast<VulkanTexture*>(attachment.texture.gfxApiObject)->imageView;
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

void VulkanRenderBackend::waitForIdleGPU()
{
	ENGINE_ASSERT(m_renderDevice.device);
	VkResult result = vkDeviceWaitIdle(m_renderDevice.device);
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
	VkPipeline pipeline = VK_NULL_HANDLE;
	VkGraphicsPipelineCreateInfo pipelineCreateInfo = {};

	graphicsPipelines.emplace_back(std::unique_ptr<VulkanGraphicsPipeline>());

	graphicsPipeline.gfxApiObject = graphicsPipelines.back().get();

	VulkanGraphicsPipeline* vkGraphicsPipeline = static_cast<VulkanGraphicsPipeline*>(graphicsPipeline.gfxApiObject);

	if (graphicsPipeline.desc.VS != nullptr)
	{
		vkGraphicsPipeline->stages.push_back(static_cast<VulkanShader*>(graphicsPipeline.desc.VS->gfxApiObject)->stageInfo);
		pipelineCreateInfo.stageCount++;
	}

	if (graphicsPipeline.desc.FS != nullptr)
	{
		vkGraphicsPipeline->stages.push_back(static_cast<VulkanShader*>(graphicsPipeline.desc.FS->gfxApiObject)->stageInfo);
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

		if (FormatSupportsDepth(engineFormat))
		{
			dynamicRenderPassInfo.depthAttachmentFormat = format;
		}

		if (FormatSupportsStencil(engineFormat))
		{
			dynamicRenderPassInfo.stencilAttachmentFormat = format;
		}
	}
	pipelineCreateInfo.pNext = &dynamicRenderPassInfo;


	/* Pipeline stages */
	pipelineCreateInfo.pStages = vkGraphicsPipeline->stages.data();

	// Vertex Input state
	{
		vkGraphicsPipeline->vertexInputState = {};
		vkGraphicsPipeline->vertexInputState.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		vkGraphicsPipeline->vertexInputState.vertexBindingDescriptionCount;
		vkGraphicsPipeline->vertexInputState.pVertexBindingDescriptions;
		vkGraphicsPipeline->vertexInputState.vertexAttributeDescriptionCount;
		vkGraphicsPipeline->vertexInputState.pVertexAttributeDescriptions;

		pipelineCreateInfo.pVertexInputState = &vkGraphicsPipeline->vertexInputState;
	}

	// Input Assembly state
	{
		vkGraphicsPipeline->inputAssemblyState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
			.topology = ConvertPrimitiveTopology(graphicsPipeline.desc.primitiveTopology),
			.primitiveRestartEnable = VK_FALSE,
		};
		pipelineCreateInfo.pInputAssemblyState = &vkGraphicsPipeline->inputAssemblyState;
	}


	// Tessellation state (Unused)
	{
		//vkGraphicsPipeline->tessellationState = {};
		//vkGraphicsPipeline->tessellationState.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;
		//pipelineCreateInfo.pTessellationState = &vkGraphicsPipeline->tessellationState;
	}

	// Viewport state (Unused static state : viewport/scissor is dynamic state by default)
	{
		//VkViewport viewport = {};
		//VkRect2D scissor = {};
		//vkGraphicsPipeline->viewportState = 
		//{
		//	.viewportCount = 1,
		//	.pViewports = &viewport,
		//	.scissorCount = 1,
		//	.pScissors = &scissor,
		//};
		//vkGraphicsPipeline->viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		//vkGraphicsPipeline->viewportState.flags = 0;
		//vkGraphicsPipeline->viewportState.viewportCount = 1;
		//vkGraphicsPipeline->viewportState.scissorCount;
		//vkGraphicsPipeline->viewportState.pScissors;
		//pipelineCreateInfo.pViewportState = &vkGraphicsPipeline->viewportState;
	}

	{
		// Rasterization state
		vkGraphicsPipeline->rasterizationState =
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
		pipelineCreateInfo.pRasterizationState = &vkGraphicsPipeline->rasterizationState;
	}


	// Multisample state
	{
		vkGraphicsPipeline->multisampleState =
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
		pipelineCreateInfo.pMultisampleState = &vkGraphicsPipeline->multisampleState;
	}

	// Depth/Stencil state
	{
		vkGraphicsPipeline->depthStencilState =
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
		pipelineCreateInfo.pDepthStencilState = &vkGraphicsPipeline->depthStencilState;
	}


	// Color blend state
	{
		VkPipelineColorBlendAttachmentState colorBlendAttachmentStates[MAX_COLOR_ATTACHMENTS_RENDER_PASS];
		for (size_t i = 0; i < renderPass.colorFormats.size(); i++)
		{
			colorBlendAttachmentStates[i] = ConvertColorBlendAttachmentDesc(graphicsPipeline.desc.colorBlendState.attachments[i]);
		}

		vkGraphicsPipeline->colorBlendState = 
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
			.logicOpEnable = graphicsPipeline.desc.colorBlendState.enableLogicOp,
			.logicOp = ConvertLogicOp(graphicsPipeline.desc.colorBlendState.logicOp),
			.attachmentCount = (uint32_t)renderPass.colorFormats.size(),
			.pAttachments = colorBlendAttachmentStates,
		};
		vkGraphicsPipeline->colorBlendState.blendConstants[0] = 1.0f;
		vkGraphicsPipeline->colorBlendState.blendConstants[1] = 1.0f;
		vkGraphicsPipeline->colorBlendState.blendConstants[2] = 1.0f;
		vkGraphicsPipeline->colorBlendState.blendConstants[3] = 1.0f;
	}
	pipelineCreateInfo.pColorBlendState = &vkGraphicsPipeline->colorBlendState;
	
	// Dynamic state
	vkGraphicsPipeline->dynamicState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = (uint32_t)vkGraphicsPipeline->enabledDynamicStates.size(),
		.pDynamicStates = vkGraphicsPipeline->enabledDynamicStates.data(),
	};

	pipelineCreateInfo.pDynamicState = &vkGraphicsPipeline->dynamicState;

	VkResult result = vkCreateGraphicsPipelines(m_renderDevice.device, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &pipeline);
	ENGINE_ASSERT_NOT_IMPLEMENTED();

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

bool VulkanRenderBackend::createVulkanSwapchain(Swapchain* genericSwapchain, VulkanSwapchain* vkSwapchain, WindowHandle window)
{
	VkResult res = VK_SUCCESS;
	VkSwapchainKHR oldSwapchain = vkSwapchain->swapchain;

	ENGINE_ASSERT(genericSwapchain);

	if (vkSwapchain->surface == VK_NULL_HANDLE)
	{
#ifdef _WIN32
		VkWin32SurfaceCreateInfoKHR create_info = {};
		create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
		create_info.hinstance = GetModuleHandle(nullptr);
		create_info.hwnd = window;
		res = vkCreateWin32SurfaceKHR(m_renderDevice.instance, &create_info, nullptr, &vkSwapchain->surface);
		ENGINE_ASSERT(res == VK_SUCCESS);
#endif // _WIN32

	}

	VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
	res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_renderDevice.physicalDevice, vkSwapchain->surface, &surfaceCapabilities);
	
	if (res == VK_SUCCESS)
	{
		uint32_t imageCount = std::max(genericSwapchain->desc.imageCount, surfaceCapabilities.minImageCount);

		VkSwapchainCreateInfoKHR swapchainCreateInfo = {};
		swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		swapchainCreateInfo.surface = vkSwapchain->surface;
		swapchainCreateInfo.minImageCount = imageCount;
		swapchainCreateInfo.imageFormat = ConvertFormat(genericSwapchain->desc.format);
		swapchainCreateInfo.imageColorSpace = ConvertColorSpace(genericSwapchain->desc.colorSpace);
		swapchainCreateInfo.imageExtent.width = vkSwapchain->width = genericSwapchain->desc.width;
		swapchainCreateInfo.imageExtent.height = vkSwapchain->height = genericSwapchain->desc.height;
		swapchainCreateInfo.imageArrayLayers = 1;
		swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapchainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
		swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		swapchainCreateInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
		swapchainCreateInfo.clipped = VK_TRUE;
		swapchainCreateInfo.oldSwapchain = oldSwapchain;

		res = vkCreateSwapchainKHR(m_renderDevice.device, &swapchainCreateInfo, nullptr, &vkSwapchain->swapchain);
		ENGINE_ASSERT(res == VK_SUCCESS);

		/* Destroy old swapchain in case we recreated it */
		if (oldSwapchain != VK_NULL_HANDLE)
		{
			for (uint32_t i = 0; i < vkSwapchain->imageViews.size(); i++)
			{
				vkDestroyImageView(m_renderDevice.device, vkSwapchain->imageViews[i], nullptr);
			}
			vkSwapchain->imageViews.clear();
			vkDestroySwapchainKHR(m_renderDevice.device, oldSwapchain, nullptr);
		}

		// Get presentable images
		uint32_t image_count;
		res = vkGetSwapchainImagesKHR(m_renderDevice.device, vkSwapchain->swapchain, &image_count, nullptr);
		ENGINE_ASSERT(res == VK_SUCCESS);

		vkSwapchain->images.resize(image_count);
		res = vkGetSwapchainImagesKHR(m_renderDevice.device, vkSwapchain->swapchain, &image_count, vkSwapchain->images.data());
		ENGINE_ASSERT(res == VK_SUCCESS);

		/* Create image views */
		vkSwapchain->imageViews.resize(image_count);
		for (uint32_t i = 0; i < image_count; i++)
		{
			VkImageViewCreateInfo imageViewCreateInfo = {};
			imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			imageViewCreateInfo.flags = 0;
			imageViewCreateInfo.image = vkSwapchain->images[i];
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

			vkCreateImageView(m_renderDevice.device, &imageViewCreateInfo, nullptr, &vkSwapchain->imageViews[i]);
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
					vkCreateSemaphore(m_renderDevice.device, &semaphoreInfo, nullptr, &frame.imageAcquiredSemaphore);
					m_deletionQueue.push([=]() { vkDestroySemaphore(m_renderDevice.device, frame.imageAcquiredSemaphore, nullptr); });
				}
			}
		}

		genericSwapchain->gfxApiObject = vkSwapchain->swapchain;

		return true;
	}

	return false;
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

bool VulkanRenderBackend::createVulkanRenderDevice()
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
		.apiVersion = m_renderDevice.VK_API_VERSION,
	};

	std::vector<const char*> instanceLayers;
	std::vector<const char*> instanceExtensions;

	bool success = m_renderDevice.setInstanceExtensionsAndLayers(instanceLayers, instanceExtensions);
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

	result = vkCreateInstance(&instanceCreateInfo, nullptr, &m_renderDevice.instance);
	ENGINE_ASSERT(result == VK_SUCCESS);

	/* VkPhysicalDevice */
	std::unordered_set<std::string> supportedPhysicalDeviceExtensions;
	std::vector<const char*> physicalDeviceExtensions;
	uint32_t physicalDeviceCount = 1;
	result = vkEnumeratePhysicalDevices(m_renderDevice.instance, &physicalDeviceCount, &m_renderDevice.physicalDevice);
	ENGINE_ASSERT(result == VK_SUCCESS || result == VK_INCOMPLETE);

	/* Properties, Extensions */
	vkGetPhysicalDeviceProperties(m_renderDevice.physicalDevice, &m_renderDevice.physicalDeviceProperties);
	m_renderDevice.limits = m_renderDevice.physicalDeviceProperties.limits;

	/* Extensions */
	uint32_t supportedExtensionsCount = 0;
	vkEnumerateDeviceExtensionProperties(m_renderDevice.physicalDevice, nullptr, &supportedExtensionsCount, nullptr);
	std::vector<VkExtensionProperties> supportedExtensionsProperties(supportedExtensionsCount);

	if (vkEnumerateDeviceExtensionProperties(m_renderDevice.physicalDevice, nullptr, &supportedExtensionsCount, &supportedExtensionsProperties.front()) == VK_SUCCESS)
	{
		for (VkExtensionProperties& extProp : supportedExtensionsProperties)
		{
			supportedPhysicalDeviceExtensions.insert(extProp.extensionName);
		}
	}

	m_renderDevice.setPhysicalDeviceExtensions(supportedPhysicalDeviceExtensions, physicalDeviceExtensions);

	/* Features */
	m_renderDevice.physicalDeviceFeatures = {};
	m_renderDevice.physicalDeviceFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	vkGetPhysicalDeviceFeatures2(m_renderDevice.physicalDevice, &m_renderDevice.physicalDeviceFeatures);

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
	if (m_renderDevice.physicalDeviceFeatures.features.depthClamp == VK_TRUE)
	{
		depthClampFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_EXT;
		depthClampFeature.pNext = VK_NULL_HANDLE;
		depthClampFeature.depthClampZeroOne = VK_TRUE;
		sync2Feature.pNext = &depthClampFeature;
	}

	m_renderDevice.physicalDeviceFeatures.pNext = &descriptorIndexingFeature;

	/* VkDevice, VkQueue */
	uint32_t queueFamilyCount = 0;
	std::vector<VkQueueFamilyProperties> queueFamilyProperties;
	vkGetPhysicalDeviceQueueFamilyProperties(m_renderDevice.physicalDevice, &queueFamilyCount, nullptr);
	queueFamilyProperties.resize(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(m_renderDevice.physicalDevice, &queueFamilyCount, queueFamilyProperties.data());

	m_renderDevice.queueFamilyIndices[QueueFamily::GRAPHICS] = m_renderDevice.getQueueFamilyIndex(VK_QUEUE_GRAPHICS_BIT, queueFamilyProperties);
	m_renderDevice.queueFamilyIndices[QueueFamily::COMPUTE] = m_renderDevice.getQueueFamilyIndex(VK_QUEUE_COMPUTE_BIT, queueFamilyProperties);
	m_renderDevice.queueFamilyIndices[QueueFamily::TRANSFER] = m_renderDevice.getQueueFamilyIndex(VK_QUEUE_TRANSFER_BIT, queueFamilyProperties);

	VkDeviceQueueCreateInfo queueCreateInfo[QueueFamily::COUNT] = {};
	for (int i = 0; i < QueueFamily::COUNT; i++)
	{
		queueCreateInfo[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo[i].pQueuePriorities = &m_renderDevice.defaultQueuePriority;
		queueCreateInfo[i].queueCount = 1u;
		queueCreateInfo[i].queueFamilyIndex = m_renderDevice.queueFamilyIndices[i];
	}

	VkDeviceCreateInfo deviceCreateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &m_renderDevice.physicalDeviceFeatures,
		.flags = 0,
		.queueCreateInfoCount = QueueFamily::COUNT,
		.pQueueCreateInfos = queueCreateInfo,
		.enabledExtensionCount = (uint32_t)physicalDeviceExtensions.size(),
		.ppEnabledExtensionNames = physicalDeviceExtensions.data(),
		.pEnabledFeatures = nullptr,
	};

	result = vkCreateDevice(m_renderDevice.physicalDevice, &deviceCreateInfo, nullptr, &m_renderDevice.device);
	ENGINE_ASSERT(result == VK_SUCCESS);

	if (result == VK_SUCCESS)
	{
		vkGetDeviceQueue(m_renderDevice.device, m_renderDevice.queueFamilyIndices[QueueFamily::GRAPHICS], 0, &m_renderDevice.queue[QueueFamily::GRAPHICS]);
		vkGetDeviceQueue(m_renderDevice.device, m_renderDevice.queueFamilyIndices[QueueFamily::COMPUTE], 0, &m_renderDevice.queue[QueueFamily::COMPUTE]);
		vkGetDeviceQueue(m_renderDevice.device, m_renderDevice.queueFamilyIndices[QueueFamily::TRANSFER], 0, &m_renderDevice.queue[QueueFamily::TRANSFER]);
	}

	m_renderDevice.loadFunctionPointers();

#ifdef ENGINE_DEBUG_BUILD
	result = m_renderDevice.fpCreateDebugUtilsMessengerEXT(m_renderDevice.instance, &debugUtilsCreateInfo, nullptr, &m_debugUtilsMessenger);
#endif

	return result == VK_SUCCESS;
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
				VkResult result = vkCreateCommandPool(m_renderDevice.device, &poolCreateInfo, nullptr, &frame.cmdPool[queueIndex]);
				ENGINE_ASSERT(VK_SUCCESS == result);
				m_deletionQueue.push([=]() { vkDestroyCommandPool(m_renderDevice.device, frame.cmdPool[queueIndex], nullptr); });

				// One command buffer per queue family, per frame
				VkCommandBufferAllocateInfo allocInfo = {};
				allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
				allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
				allocInfo.commandBufferCount = 1;
				allocInfo.commandPool = frame.cmdPool[queueIndex];
				result = vkAllocateCommandBuffers(m_renderDevice.device, &allocInfo, &frame.cmdBuffer[queueIndex]);
				ENGINE_ASSERT(VK_SUCCESS == result);
			}

			if (frame.cmdBufferCompletedExecutionFence[queueIndex] == VK_NULL_HANDLE)
			{
				VkFenceCreateInfo fenceInfo = {};
				fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
				fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
				VkResult result = vkCreateFence(m_renderDevice.device, &fenceInfo, nullptr, &frame.cmdBufferCompletedExecutionFence[queueIndex]);
				ENGINE_ASSERT(result == VK_SUCCESS);
				m_deletionQueue.push([=]() { vkDestroyFence(m_renderDevice.device, frame.cmdBufferCompletedExecutionFence[queueIndex], nullptr); });
			}

			if (frame.queueSubmitSemaphore == VK_NULL_HANDLE)
			{
				VkSemaphoreCreateInfo semaphoreInfo = {};
				semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
				VkResult result = vkCreateSemaphore(m_renderDevice.device, &semaphoreInfo, nullptr, &frame.queueSubmitSemaphore);
				ENGINE_ASSERT(result == VK_SUCCESS);
				m_deletionQueue.push([=]() { vkDestroySemaphore(m_renderDevice.device, frame.queueSubmitSemaphore, nullptr); });
			}
		}
	}

	return true;
}

VulkanRenderBackend::~VulkanRenderBackend()
{

}

#endif ENGINE_PLATFORM_VULKAN // ENGINE_PLATFORM_VULKAN
