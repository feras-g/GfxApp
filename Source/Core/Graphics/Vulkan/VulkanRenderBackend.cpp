#ifdef ENGINE_PLATFORM_VULKAN

#include "VulkanRenderBackend.h"

#include <Core/Graphics/Renderers/MipChainGenerator.hpp>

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
	createDefaultResources();

    return success;
}

void VulkanRenderBackend::cleanup()
{
	vkDeviceWaitIdle(m_VulkanContext.device);
	vkDestroySwapchainKHR(m_VulkanContext.device, m_vkSwapchain->swapchain, nullptr);
	for (uint32_t i = 0; i < m_vkSwapchain->images.size(); i++)
	{
		vkDestroyImageView(m_VulkanContext.device, m_vkSwapchain->imageViews[i], nullptr);
	}

	vkDestroySurfaceKHR(m_VulkanContext.instance, m_vkSwapchain->surface, nullptr);
	m_deletionQueue.execute();

	m_textureManager.destroyAll();
	m_graphicsPipelineManager.destroyAll();
	m_bufferManager.destroyAll();
	m_shaderManager.destroyAll();
	m_samplerManager.destroyAll();
	m_computePipelineManager.destroyAll();
	m_descriptorSetManager.destroyAll();
	m_descriptorSetLayoutManager.destroyAll();
	m_descriptorPoolManager.destroyAll();

	vkDestroyDevice(m_VulkanContext.device, nullptr);

#ifdef ENGINE_DEBUG_BUILD
	// Destroy the callback after destroying device to still catch device validation errors during device destruction
	m_VulkanContext.fpDestroyDebugUtilsMessengerEXT(m_VulkanContext.instance, m_VulkanContext.debugUtilsMessenger, nullptr);
#endif // ENGINE_DEBUG_BUILD
	vkDestroyInstance(m_VulkanContext.instance, nullptr);
}

void VulkanRenderBackend::copyBuffer(const Buffer& src, const Buffer& dst, uint32_t srcOffset, uint32_t dstOffset, uint32_t copySize)
{
	VkBufferCopy2 copyBufferRegion =
	{
		.sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
		.srcOffset = srcOffset,
		.dstOffset = dstOffset,
		.size = copySize,
	};

	VulkanBuffer* pSrcBuffer = m_bufferManager.getPtrToResource(src.gfxApiResourceHandle);
	VulkanBuffer* pDstBuffer = m_bufferManager.getPtrToResource(dst.gfxApiResourceHandle);
	ENGINE_ASSERT(pSrcBuffer && pDstBuffer);


	VkCopyBufferInfo2 copyBufferInfo =
	{
		.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
		.srcBuffer = pSrcBuffer->buffer,
		.dstBuffer = pDstBuffer->buffer,
		.regionCount = 1,
		.pRegions = &copyBufferRegion
	};

	CommandBuffer cmdBuffer;
	beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_TRANSFER);
	vkCmdCopyBuffer2(*static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr), &copyBufferInfo);
	submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_TRANSFER);
}

bool VulkanRenderBackend::createSwapchain(Swapchain& swapchain, WindowHandle window)
{
	if (m_vkSwapchain == nullptr)
	{
		m_vkSwapchain = std::make_unique<VulkanSwapchain>();
	}

	VkResult res = VK_SUCCESS;
	VkSwapchainKHR oldSwapchain = m_vkSwapchain->swapchain;

	if (m_vkSwapchain->surface == VK_NULL_HANDLE)
	{
#ifdef _WIN32
		VkWin32SurfaceCreateInfoKHR create_info = {};
		create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
		create_info.hinstance = GetModuleHandle(nullptr);
		create_info.hwnd = window;
		VK_ASSERT_SUCCESS(vkCreateWin32SurfaceKHR(m_VulkanContext.instance, &create_info, nullptr, &m_vkSwapchain->surface));
#endif // _WIN32
	}

	VkSurfaceCapabilitiesKHR surfaceCapabilities = {};
	VK_ASSERT_SUCCESS(res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_VulkanContext.physicalDevice, m_vkSwapchain->surface, &surfaceCapabilities));

	if (res == VK_SUCCESS)
	{
		uint32_t imageCount = std::max(swapchain.desc.imageCount, surfaceCapabilities.minImageCount);

		VkSwapchainCreateInfoKHR swapchainCreateInfo = {};
		swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		swapchainCreateInfo.surface = m_vkSwapchain->surface;
		swapchainCreateInfo.minImageCount = imageCount;
		swapchainCreateInfo.imageFormat = ConvertFormat(swapchain.desc.format);
		swapchainCreateInfo.imageColorSpace = ConvertColorSpace(swapchain.desc.colorSpace);
		swapchainCreateInfo.imageExtent.width = m_vkSwapchain->width = swapchain.desc.width;
		swapchainCreateInfo.imageExtent.height = m_vkSwapchain->height = swapchain.desc.height;
		swapchainCreateInfo.imageArrayLayers = 1;
		swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapchainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
		swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		swapchainCreateInfo.presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
		swapchainCreateInfo.clipped = VK_TRUE;
		swapchainCreateInfo.oldSwapchain = oldSwapchain;

		VK_ASSERT_SUCCESS(res = vkCreateSwapchainKHR(m_VulkanContext.device, &swapchainCreateInfo, nullptr, &m_vkSwapchain->swapchain));
		/* Destroy old swapchain in case we recreated it */
		if (oldSwapchain != VK_NULL_HANDLE)
		{
			for (uint32_t i = 0; i < m_vkSwapchain->imageViews.size(); i++)
			{
				vkDestroyImageView(m_VulkanContext.device, m_vkSwapchain->imageViews[i], nullptr);
			}
			m_vkSwapchain->imageViews.clear();
			vkDestroySwapchainKHR(m_VulkanContext.device, oldSwapchain, nullptr);
		}

		// Get presentable images
		uint32_t image_count;
		VK_ASSERT_SUCCESS(res = vkGetSwapchainImagesKHR(m_VulkanContext.device, m_vkSwapchain->swapchain, &image_count, nullptr));

		m_vkSwapchain->images.resize(image_count);
		VK_ASSERT_SUCCESS(res = vkGetSwapchainImagesKHR(m_VulkanContext.device, m_vkSwapchain->swapchain, &image_count, m_vkSwapchain->images.data()));

		m_vkSwapchain->imageViews.resize(image_count);
		for (uint32_t i = 0; i < image_count; i++)
		{
			/* Create image views */
			VkImageViewCreateInfo imageViewCreateInfo = {};
			imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			imageViewCreateInfo.flags = 0;
			imageViewCreateInfo.image = m_vkSwapchain->images[i];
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

			// Swapchain image views are destroyed when calling vkDestroySwapchain()
			vkCreateImageView(m_VulkanContext.device, &imageViewCreateInfo, nullptr, &m_vkSwapchain->imageViews[i]);

			VulkanTexture vkSwapchainColorAttachment = {};
			vkSwapchainColorAttachment.image = m_vkSwapchain->images[i];
			vkSwapchainColorAttachment.imageView = m_vkSwapchain->imageViews[i];
			vkSwapchainColorAttachment.memory = VK_NULL_HANDLE;
			vkSwapchainColorAttachment.imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			vkSwapchainColorAttachment.imageUsageFlags = ImageUsage::USAGE_COLOR_ATTACHMENT;

			Texture swapchainColorAttachment = {};
			swapchainColorAttachment.debugName = "Swapchain Color Attachement";
			swapchainColorAttachment.desc.width = swapchain.desc.width;
			swapchainColorAttachment.desc.height = swapchain.desc.height;
			swapchainColorAttachment.desc.format = swapchain.desc.format;
			swapchainColorAttachment.desc.imageUsage = ImageUsage::USAGE_COLOR_ATTACHMENT;
			swapchainColorAttachment.gfxApiResourceHandle = createVulkanImage(swapchainColorAttachment.debugName, swapchainColorAttachment.desc);

			swapchain.textures.push_back(swapchainColorAttachment);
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
					vkCreateSemaphore(m_VulkanContext.device, &semaphoreInfo, nullptr, &frame.imageAcquiredSemaphore);
					pushToDeletionQueue([=]() { vkDestroySemaphore(m_VulkanContext.device, frame.imageAcquiredSemaphore, nullptr); });
				}
			}
		}

		swapchain.gfxApiObjectPtr = m_vkSwapchain->swapchain;

		if (this->swapchain == nullptr)
		{
			this->swapchain = std::make_unique<Swapchain>();
			*(this->swapchain) = swapchain;
		}
		return true;
	}

	return false;
}

void VulkanRenderBackend::createTexture(Texture& texture, void* initialData, size_t initialDataSize, bool generateMipMaps)
{
	ENGINE_ASSERT(texture.desc.imageAspect != ImageAspect::ASPECT_NONE);
	ENGINE_ASSERT(texture.desc.imageUsage != ImageUsage::USAGE_NONE);

	if (generateMipMaps)
	{
		texture.desc.mipLevels = std::log2(std::max(texture.desc.width, texture.desc.height)) + 1;
	}

	texture.desc.imageUsage = static_cast<ImageUsage>(texture.desc.imageUsage | ImageUsage::USAGE_TRANSFER_DST | ImageUsage::USAGE_STORAGE);

	texture.gfxApiResourceHandle = createVulkanImage(texture.debugName, texture.desc);
	LOG_INFO("Texture Handle : {}", texture.gfxApiResourceHandle.getHandle());

	VulkanTexture* pVulkanTexture = m_textureManager.getPtrToResource(texture.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanTexture);

	/* Allocate GPU memory for image */
	VkMemoryRequirements imgMemoryRequirements = {};
	vkGetImageMemoryRequirements(m_VulkanContext.device, pVulkanTexture->image, &imgMemoryRequirements);
	VkMemoryPropertyFlags memoryPropertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	assert(&m_VulkanContext.physicalDeviceMemoryProperties);

	const uint32_t memoryCount = 5;
	int32_t memoryTypeIndex = -1;
	for (int32_t i = 0; i < memoryCount; ++i)
	{
		// Is the current memory type required ?
		const uint32_t memoryTypeBits = (1 << i);
		const bool isRequiredMemoryType = imgMemoryRequirements.memoryTypeBits & memoryTypeBits;

		// Does the current memory type have the required properties ?
		const VkMemoryPropertyFlags memoryTypeProperties =
			m_VulkanContext.physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags;
		const bool hasRequiredProperties =
			(memoryTypeProperties & memoryPropertyFlags) == memoryPropertyFlags;

		if (isRequiredMemoryType && hasRequiredProperties)
		{
			memoryTypeIndex = i;
			break;
		}
	}

	ENGINE_ASSERT(memoryTypeIndex != -1);
	VkMemoryAllocateInfo imgMemoryAllocateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = imgMemoryRequirements.size,
		.memoryTypeIndex = static_cast<uint32_t>(memoryTypeIndex),
	};
	vkAllocateMemory(m_VulkanContext.device, &imgMemoryAllocateInfo, nullptr, &pVulkanTexture->memory);
	vkBindImageMemory(m_VulkanContext.device, pVulkanTexture->image, pVulkanTexture->memory, 0);

	const VkImageSubresourceRange wholeImageRange = { 
		.aspectMask = ConvertImageAspect(texture.desc.imageAspect),  .baseMipLevel = 0, .levelCount = VK_REMAINING_MIP_LEVELS, .baseArrayLayer = 0, .layerCount = VK_REMAINING_ARRAY_LAYERS };

	// Initialize image content with provided data, or clear it
	CommandBuffer cmdBuffer;
	if (initialData != nullptr)
	{
		beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_TRANSFER);

		/* TODO: Simplify copying (avoid staging buffer) using VK_EXT_host_image_copy https://www.khronos.org/blog/copying-images-on-the-host-in-vulkan */
		addImageMemoryBarrier(cmdBuffer, texture, ImageLayout::TRANSFER_DST);

		/* Copy initial data to staging buffer */
		Buffer imageStagingBuffer;
		imageStagingBuffer.debugName = "Image 1Staging Buffer";
		imageStagingBuffer.desc.usageFlags = BufferDesc::Usage::TRANSFER_SRC;
		imageStagingBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		imageStagingBuffer.desc.sizeBytes = initialDataSize;
		imageStagingBuffer.gfxApiResourceHandle = createVulkanBuffer(imageStagingBuffer.debugName, imageStagingBuffer.desc);

		VulkanBuffer* pVulkanBuffer = m_bufferManager.getPtrToResource(imageStagingBuffer.gfxApiResourceHandle);
		ENGINE_ASSERT(pVulkanBuffer);
		void* imageStagingBufferPtr = mapBuffer(imageStagingBuffer, 0, VK_WHOLE_SIZE);
		memcpy(imageStagingBufferPtr, initialData, initialDataSize);
		unmapBuffer(imageStagingBuffer);

		/* Copy staging buffer to image */
		VkBufferImageCopy copyRegion = 
		{
			.bufferOffset = 0,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageSubresource {.aspectMask = ConvertImageAspect(texture.desc.imageAspect), .mipLevel = 0, .baseArrayLayer = 0, .layerCount = texture.desc.arrayLayers },
			.imageOffset { 0,0,0 },
			.imageExtent { texture.desc.width, texture.desc.height, texture.desc.depth },
		};
		vkCmdCopyBufferToImage(*static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr), pVulkanBuffer->buffer, pVulkanTexture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
		submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_TRANSFER);
		m_bufferManager.destroy(imageStagingBuffer.gfxApiResourceHandle);
	}

	// Layout transition
	if ((texture.desc.imageUsage & ImageUsage::USAGE_STORAGE) == ImageUsage::USAGE_STORAGE)
	{
		beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
		addImageMemoryBarrier(cmdBuffer, texture, ImageLayout::GENERAL);
		submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_COMPUTE);
	}
	else if ((texture.desc.imageUsage & ImageUsage::USAGE_SAMPLED) == ImageUsage::USAGE_SAMPLED)
	{
		beginSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
		addImageMemoryBarrier(cmdBuffer, texture, ImageLayout::SHADER_READ_ONLY);
		submitSingleUseCommandBuffer(cmdBuffer, QueueFamily::QF_GRAPHICS);
	}

	/* Create image view for the whole image */
	VkImageViewCreateInfo imageViewInfo =
	{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.flags = 0,
		.image = pVulkanTexture->image,
		.viewType = static_cast<VkImageViewType>(ConvertImageType(texture.desc.imageType)),
		.format = ConvertFormat(texture.desc.format),
		.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
		.subresourceRange = wholeImageRange,
	};
	VK_ASSERT_SUCCESS(vkCreateImageView(m_VulkanContext.device, &imageViewInfo, nullptr, &pVulkanTexture->imageView));

	/* Create image view for each mip level */
	for (uint32_t mipLevel = 0; mipLevel < texture.desc.mipLevels; mipLevel++)
	{
		const VkImageSubresourceRange mipLevelSubresource = { .aspectMask = ConvertImageAspect(texture.desc.imageAspect),  .baseMipLevel = mipLevel, .levelCount = 1, .baseArrayLayer = 0, .layerCount = VK_REMAINING_ARRAY_LAYERS };
		VkImageViewCreateInfo imageViewInfo =
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.flags = 0,
			.image = pVulkanTexture->image,
			.viewType = static_cast<VkImageViewType>(ConvertImageType(texture.desc.imageType)),
			.format = ConvertFormat(texture.desc.format),
			.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY },
			.subresourceRange = mipLevelSubresource,
		};
		VK_ASSERT_SUCCESS(vkCreateImageView(m_VulkanContext.device, &imageViewInfo, nullptr, &pVulkanTexture->mipLevelImageView[mipLevel]));
	}

	if (generateMipMaps)
	{
		MipChainGenerator::generate(*this, texture);
	}
}

ResourceHandle VulkanRenderBackend::createVulkanBuffer(const char* debugName, BufferDesc desc)
{
	ENGINE_ASSERT(debugName);

	VkBufferCreateInfo bufferInfo =
	{
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = desc.sizeBytes,
		.usage = ConvertBufferUsageFlags(desc.usageFlags),
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
	};

	VulkanBuffer vkBuffer;

	VK_ASSERT_SUCCESS(vkCreateBuffer(m_VulkanContext.device, &bufferInfo, nullptr, &vkBuffer.buffer));

	VkMemoryRequirements bufferMemoryRequirements = {};
	vkGetBufferMemoryRequirements(m_VulkanContext.device, vkBuffer.buffer, &bufferMemoryRequirements);

	VkMemoryPropertyFlags memoryType = ConvertMemoryPropertyFlags(desc.memoryTypeFlags);
	int32_t memoryTypeIndex = findMemoryTypeIndex(&m_VulkanContext.physicalDeviceMemoryProperties, bufferMemoryRequirements.memoryTypeBits, memoryType);

	if (memoryTypeIndex == -1)
	{
		LOG_INFO("{}", memoryTypeIndex);
		ENGINE_ASSERT(false);
	}

	VkMemoryAllocateInfo bufferMemoryAllocateInfo = {};
	bufferMemoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	bufferMemoryAllocateInfo.memoryTypeIndex = memoryTypeIndex;
	bufferMemoryAllocateInfo.allocationSize = bufferMemoryRequirements.size;
	VK_ASSERT_SUCCESS(vkAllocateMemory(m_VulkanContext.device, &bufferMemoryAllocateInfo, nullptr, &vkBuffer.memory));
	VK_ASSERT_SUCCESS(vkBindBufferMemory(m_VulkanContext.device, vkBuffer.buffer, vkBuffer.memory, 0));

	m_VulkanContext.setDebugName(vkBuffer.buffer, debugName);

	return m_bufferManager.add(vkBuffer);
}

ResourceHandle VulkanRenderBackend::createVulkanImage(const char* debugName, TextureDesc desc)
{
	ENGINE_ASSERT(debugName);
	ENGINE_ASSERT(ConvertImageUsageFlags(desc.imageUsage));

	VulkanTexture vkTexture;
	VkImageCreateInfo imageCreateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.flags = 0,
		.imageType = ConvertImageType(desc.imageType),
		.format = ConvertFormat(desc.format),
		.extent = {.width = desc.width, .height = desc.height, .depth = desc.depth },
		.mipLevels = desc.mipLevels,
		.arrayLayers = desc.arrayLayers,
		.samples = (VkSampleCountFlagBits)desc.sampleCount,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = ConvertImageUsageFlags(desc.imageUsage),
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.queueFamilyIndexCount = 0,
		.pQueueFamilyIndices = VK_NULL_HANDLE,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
	};
	
	vkTexture.imageUsageFlags = imageCreateInfo.usage;

	VK_ASSERT_SUCCESS(vkCreateImage(m_VulkanContext.device, &imageCreateInfo, nullptr, &vkTexture.image));


	m_VulkanContext.setDebugName(vkTexture.image, debugName);

	return m_textureManager.add(vkTexture);
}

ResourceHandle VulkanRenderBackend::createVulkanShaderModule(const char* debugName, ShaderDesc desc)
{
	ENGINE_ASSERT(debugName);

	VulkanShader vkShader;
	vkShader.stageInfo.stage = ConvertShaderStage(desc.stage);
	vkShader.stageInfo.pName = "main";

	std::vector<uint32_t> spirvBytecode = ShaderCompiler::compileHLSLtoSPIRV(desc.shaderFilename, desc.stage);

	if (not spirvBytecode.empty())
	{
		VkShaderModuleCreateInfo moduleCreateInfo =
		{
			.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
			.flags = 0,
			.codeSize = spirvBytecode.size() * sizeof(uint32_t),
			.pCode = spirvBytecode.data(),
		};

		VK_ASSERT_SUCCESS(vkCreateShaderModule(m_VulkanContext.device, &moduleCreateInfo, nullptr, &vkShader.stageInfo.module));

		m_VulkanContext.setDebugName(vkShader.stageInfo.module, debugName);

		return m_shaderManager.add(vkShader);
	}

	return ResourceHandle::invalidHandle();

}

ResourceHandle VulkanRenderBackend::createVulkanGraphicsPipeline(const char* debugName, const GraphicsPipelineDesc& desc, const RenderPassDesc& renderPassDesc)
{
	ENGINE_ASSERT(debugName);

	VulkanGraphicsPipeline vkGraphicsPipeline;

	VkGraphicsPipelineCreateInfo pipelineCreateInfo = 
	{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
	};

	std::vector<ResourceHandle> shaderHandles;

	if (desc.VS.isValid())
	{
		shaderHandles.push_back(desc.VS);
	}

	if (desc.FS.isValid())
	{
		shaderHandles.push_back(desc.FS);
	}

	for (const ResourceHandle& shaderHandle : shaderHandles)
	{
		VulkanShader const * pVulkanShader = m_shaderManager.getPtrToConstResource(shaderHandle);
		ENGINE_ASSERT(pVulkanShader);
		vkGraphicsPipeline.stages.push_back(pVulkanShader->stageInfo);
		pipelineCreateInfo.stageCount++;
	}

	std::vector<VkDescriptorSetLayout> vkDescriptorSetLayouts;
	for (const DescriptorSetLayout& descriptorSetLayoutWrapper : desc.descriptorSetLayouts)
	{
		bool isHandleValid = descriptorSetLayoutWrapper.gfxApiResourceHandle.isValid();
		ENGINE_ASSERT(isHandleValid);
		vkDescriptorSetLayouts.push_back(m_descriptorSetLayoutManager.getPtrToResource(descriptorSetLayoutWrapper.gfxApiResourceHandle)->descriptorSetLayout);
	}

	std::vector<VkPushConstantRange> vkPushConstantRanges;
	for (const PushConstantRange& r : desc.pushConstantRanges)
	{
		vkPushConstantRanges.emplace_back(VkPushConstantRange{ ConvertShaderStageFlags(r.shaderStage), r.offset, r.size });
	}

	VkPipelineLayoutCreateInfo pipelineLayoutInfo =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = static_cast<uint32_t>(vkDescriptorSetLayouts.size()),
		.pSetLayouts = vkDescriptorSetLayouts.data(),
		.pushConstantRangeCount = (uint32_t)vkPushConstantRanges.size(),
		.pPushConstantRanges = vkPushConstantRanges.data()
	};
	
	VK_ASSERT_SUCCESS(vkCreatePipelineLayout(m_VulkanContext.device, &pipelineLayoutInfo, nullptr, &vkGraphicsPipeline.pipelineLayout));
	
	pipelineCreateInfo.layout = vkGraphicsPipeline.pipelineLayout;

	/* Render pass (Dynamic rendering) */
	VkPipelineRenderingCreateInfo dynamicRenderPassInfo = {};
	std::vector<VkFormat> colorFormats;
	for (const Format& format : renderPassDesc.colorFormats)
	{
		colorFormats.push_back(ConvertFormat(format));
	}

	dynamicRenderPassInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	dynamicRenderPassInfo.viewMask = 0;
	dynamicRenderPassInfo.colorAttachmentCount = (uint32_t)colorFormats.size();
	dynamicRenderPassInfo.pColorAttachmentFormats = colorFormats.data();

	if (renderPassDesc.depthStencilFormat != Format::NONE)
	{
		const VkFormat format = ConvertFormat(renderPassDesc.depthStencilFormat);

		if (formatSupportsDepth(renderPassDesc.depthStencilFormat))
		{
			dynamicRenderPassInfo.depthAttachmentFormat = format;
		}

		if (formatSupportsStencil(renderPassDesc.depthStencilFormat))
		{
			dynamicRenderPassInfo.stencilAttachmentFormat = format;
		}
	}
	pipelineCreateInfo.pNext = &dynamicRenderPassInfo;

	/* Pipeline stages */
	pipelineCreateInfo.pStages = vkGraphicsPipeline.stages.data();

	// Input Assembly state
	vkGraphicsPipeline.inputAssemblyState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = ConvertPrimitiveTopology(desc.primitiveTopology),
		.primitiveRestartEnable = VK_FALSE,
	};
	pipelineCreateInfo.pInputAssemblyState = &vkGraphicsPipeline.inputAssemblyState;


	// Vertex Input state
	vkGraphicsPipeline.vertexInputState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 0,
		.pVertexBindingDescriptions = VK_NULL_HANDLE,
		.vertexAttributeDescriptionCount = 0,
		.pVertexAttributeDescriptions = VK_NULL_HANDLE,
	};

	std::vector<VkVertexInputBindingDescription> vertexBindingDescriptions(desc.vertexInputState.vertexBindings.size());
	std::vector<VkVertexInputAttributeDescription> vertexAttributeDescriptions(desc.vertexInputState.vertexAttributes.size());

	if (desc.vertexInputState.vertexBindings.size() > 0 && desc.vertexInputState.vertexAttributes.size() > 0)
	{

		for (size_t i = 0; i < vertexBindingDescriptions.size(); i++)
		{
			const VertexInputBindingDesc& bindingDesc = desc.vertexInputState.vertexBindings[i];
			vertexBindingDescriptions[i].binding = bindingDesc.index;
			vertexBindingDescriptions[i].inputRate = (VkVertexInputRate)bindingDesc.inputRate;
			vertexBindingDescriptions[i].stride = bindingDesc.stride;
		}

		for (size_t i = 0; i < vertexAttributeDescriptions.size(); i++)
		{
			const VertexInputAttributeDesc& attributeDesc = desc.vertexInputState.vertexAttributes[i];
			vertexAttributeDescriptions[i].binding = attributeDesc.bindingIndex;
			vertexAttributeDescriptions[i].format = ConvertFormat(attributeDesc.format);
			vertexAttributeDescriptions[i].location = attributeDesc.location;
			vertexAttributeDescriptions[i].offset = attributeDesc.offset;
		}

		vkGraphicsPipeline.vertexInputState =
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
			.vertexBindingDescriptionCount = static_cast<uint32_t>(desc.vertexInputState.vertexBindings.size()),
			.pVertexBindingDescriptions = vertexBindingDescriptions.data(),
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(desc.vertexInputState.vertexAttributes.size()),
			.pVertexAttributeDescriptions = vertexAttributeDescriptions.data(),
		};
	}
	pipelineCreateInfo.pVertexInputState = &vkGraphicsPipeline.vertexInputState;


	// Tessellation state (Unused)
	//vkGraphicsPipeline.tessellationState = {};
	//vkGraphicsPipeline.tessellationState.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;
	//pipelineCreateInfo.pTessellationState = &vkGraphicsPipeline.tessellationState;

	// Viewport state (Unused static state : viewport/scissor is dynamic state by default)
	vkGraphicsPipeline.viewportState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.pViewports = VK_NULL_HANDLE,
		.scissorCount = 1,
		.pScissors = VK_NULL_HANDLE,
	};
	pipelineCreateInfo.pViewportState = &vkGraphicsPipeline.viewportState;


	// Rasterization state
	vkGraphicsPipeline.rasterizationState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.flags = 0, // Unused as of Vulkan 1.3 https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineRasterizationStateCreateFlags.html
		.depthClampEnable = desc.rasterizationState.depthBiasClamp > 0.0f ? VK_TRUE : VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = ConvertPolygonMode(desc.rasterizationState.polygonMode),
		.cullMode = ConvertCullMode(desc.rasterizationState.cullMode),
		.frontFace = ConvertFrontFace(desc.rasterizationState.frontFace),
		.depthBiasEnable = desc.rasterizationState.depthBias > 0.0f ? VK_TRUE : VK_FALSE,
		.depthBiasConstantFactor = desc.rasterizationState.depthBias,
		.depthBiasClamp = desc.rasterizationState.depthBiasClamp,
		.depthBiasSlopeFactor = desc.rasterizationState.depthBiasSlopeFactor,
		.lineWidth = 1.0f,
	};
	pipelineCreateInfo.pRasterizationState = &vkGraphicsPipeline.rasterizationState;

	// Multisample state
	vkGraphicsPipeline.multisampleState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.flags = 0,
		.rasterizationSamples = static_cast<VkSampleCountFlagBits>(desc.multisampleState.rasterizationSampleCount),
		.sampleShadingEnable = VK_FALSE,
		.minSampleShading = 0.0f,
		.pSampleMask = &desc.multisampleState.sampleMask,
		.alphaToCoverageEnable = desc.multisampleState.enableAlphaToCoverage,
		.alphaToOneEnable = VK_FALSE,
	};
	pipelineCreateInfo.pMultisampleState = &vkGraphicsPipeline.multisampleState;

	// Depth/Stencil state
	vkGraphicsPipeline.depthStencilState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		.flags = 0,
		.depthTestEnable = desc.depthStencilState.enableDepthTest,
		.depthWriteEnable = desc.depthStencilState.enableDepthWrite,
		.depthCompareOp = ConvertCompareOp(desc.depthStencilState.depthCompareOp),
		.depthBoundsTestEnable = desc.depthStencilState.enableDepthBoundsTest,
		.stencilTestEnable = desc.depthStencilState.enableStencilTest,
		.front = ConvertStencilOpState(desc.depthStencilState.frontFace),
		.back = ConvertStencilOpState(desc.depthStencilState.backFace),
		.minDepthBounds = 0.0f,
		.maxDepthBounds = 1.0f,
	};
	pipelineCreateInfo.pDepthStencilState = &vkGraphicsPipeline.depthStencilState;

	// Color blend state
	VkPipelineColorBlendAttachmentState colorBlendAttachmentStates[MAX_COLOR_ATTACHMENTS_RENDER_PASS];
	for (size_t i = 0; i < renderPassDesc.colorFormats.size(); i++)
	{
		colorBlendAttachmentStates[i] = ConvertColorBlendAttachmentDesc(desc.colorBlendState.attachments[i]);
	}

	vkGraphicsPipeline.colorBlendState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = desc.colorBlendState.enableLogicOp,
		.logicOp = ConvertLogicOp(desc.colorBlendState.logicOp),
		.attachmentCount = (uint32_t)renderPassDesc.colorFormats.size(),
		.pAttachments = colorBlendAttachmentStates,
	};
	vkGraphicsPipeline.colorBlendState.blendConstants[0] = 1.0f;
	vkGraphicsPipeline.colorBlendState.blendConstants[1] = 1.0f;
	vkGraphicsPipeline.colorBlendState.blendConstants[2] = 1.0f;
	vkGraphicsPipeline.colorBlendState.blendConstants[3] = 1.0f;

	pipelineCreateInfo.pColorBlendState = &vkGraphicsPipeline.colorBlendState;

	// Dynamic state
	vkGraphicsPipeline.dynamicState =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = (uint32_t)vkGraphicsPipeline.enabledDynamicStates.size(),
		.pDynamicStates = vkGraphicsPipeline.enabledDynamicStates.data(),
	};
	pipelineCreateInfo.pDynamicState = &vkGraphicsPipeline.dynamicState;

	VK_ASSERT_SUCCESS(vkCreateGraphicsPipelines(m_VulkanContext.device, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &vkGraphicsPipeline.pipeline));

	m_VulkanContext.setDebugName(vkGraphicsPipeline.pipeline, debugName);

	return m_graphicsPipelineManager.add(vkGraphicsPipeline);
}

ResourceHandle VulkanRenderBackend::createVulkanSampler(const char* debugName, const SamplerDesc& desc)
{
	ENGINE_ASSERT(debugName);

	VulkanSampler vkSampler;

	VkSamplerCreateInfo samplerInfo =
	{
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.flags = 0,
		.magFilter = static_cast<VkFilter>(desc.filtering.magFilter),
		.minFilter = static_cast<VkFilter>(desc.filtering.minFilter),
		.mipmapMode = static_cast<VkSamplerMipmapMode>(desc.filtering.mipFilter),
		.addressModeU = static_cast<VkSamplerAddressMode>(desc.addressMode.U),
		.addressModeV = static_cast<VkSamplerAddressMode>(desc.addressMode.V),
		.addressModeW = static_cast<VkSamplerAddressMode>(desc.addressMode.W),
		.mipLodBias = 0.0f, // hardcoded
		.anisotropyEnable = desc.enableAnisotropy,
		.maxAnisotropy = m_VulkanContext.limits.maxSamplerAnisotropy,
		.compareEnable = false, // hardcoded
		.compareOp = VK_COMPARE_OP_ALWAYS,// hardcoded
		.minLod = 0,// hardcoded
		.maxLod = VK_LOD_CLAMP_NONE,// hardcoded
		.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK,// hardcoded
		.unnormalizedCoordinates = VK_FALSE,
	};
	
	VK_ASSERT_SUCCESS(vkCreateSampler(m_VulkanContext.device, &samplerInfo, nullptr, &vkSampler.sampler));

	m_VulkanContext.setDebugName(vkSampler.sampler, debugName);

	return m_samplerManager.add(vkSampler);
}

ResourceHandle VulkanRenderBackend::createVulkanComputePipeline(const char* debugName, const ComputePipelineDesc& desc)
{
	ENGINE_ASSERT(debugName);

	VulkanComputePipeline vulkanComputePipeline;

	std::vector<VkDescriptorSetLayout> descriptorSetLayouts;
	
	VulkanShader const* pVulkanShader = m_shaderManager.getPtrToConstResource(desc.CS);
	ENGINE_ASSERT(pVulkanShader);
	for (const DescriptorSetLayout& descriptorSetLayoutWrapper : desc.descriptorSetLayouts)
	{
		descriptorSetLayouts.push_back(m_descriptorSetLayoutManager.getPtrToResource(descriptorSetLayoutWrapper.gfxApiResourceHandle)->descriptorSetLayout);
	}

	std::vector<VkPushConstantRange> vkPushConstantRanges;
	for (const PushConstantRange& r : desc.pushConstantRanges)
	{
		vkPushConstantRanges.emplace_back(VkPushConstantRange{ VK_SHADER_STAGE_COMPUTE_BIT, r.offset, r.size });
	}
	
	VkPipelineLayoutCreateInfo pipelineLayoutInfo =
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size()),
		.pSetLayouts = descriptorSetLayouts.data(),
		.pushConstantRangeCount = (uint32_t)vkPushConstantRanges.size(),
		.pPushConstantRanges = vkPushConstantRanges.data(),
	};

	VK_ASSERT_SUCCESS(vkCreatePipelineLayout(m_VulkanContext.device, &pipelineLayoutInfo, nullptr, &vulkanComputePipeline.pipelineLayout));

	VkComputePipelineCreateInfo computePipelineInfo = 
	{
		.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
		.stage = pVulkanShader->stageInfo,
		.layout = vulkanComputePipeline.pipelineLayout,
	};

	VK_ASSERT_SUCCESS(vkCreateComputePipelines(m_VulkanContext.device, VK_NULL_HANDLE, 1, &computePipelineInfo, nullptr, &vulkanComputePipeline.pipeline));

	m_VulkanContext.setDebugName(vulkanComputePipeline.pipeline, debugName);

	return m_computePipelineManager.add(vulkanComputePipeline);
}

void VulkanRenderBackend::createDescriptorSetLayout(DescriptorSetLayout& layout)
{
	layout.gfxApiResourceHandle = createVulkanDescriptorSetLayout(layout.debugName, layout);
}

ResourceHandle VulkanRenderBackend::createVulkanDescriptorSetLayout(const char* debugName, const DescriptorSetLayout& layout)
{
	ENGINE_ASSERT(debugName);

	VulkanDescriptorSetLayout vulkanDescriptorSetLayout;

	vulkanDescriptorSetLayout.descriptorSetLayout = VK_NULL_HANDLE;

	for (size_t bindingIdx = 0; bindingIdx < layout.bindings.size(); bindingIdx++)
	{
		vulkanDescriptorSetLayout.bindings.push_back(ConvertDescriptorSetLayoutBinding(layout.bindings[bindingIdx]));
	}

	VkDescriptorSetLayoutCreateInfo descriptorSetLayoutInfo =
	{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = static_cast<uint32_t>(vulkanDescriptorSetLayout.bindings.size()),
		.pBindings = vulkanDescriptorSetLayout.bindings.data(),
	};

	VK_ASSERT_SUCCESS(vkCreateDescriptorSetLayout(m_VulkanContext.device, &descriptorSetLayoutInfo, nullptr, &vulkanDescriptorSetLayout.descriptorSetLayout));

	m_VulkanContext.setDebugName(vulkanDescriptorSetLayout.descriptorSetLayout, debugName);

	return m_descriptorSetLayoutManager.add(vulkanDescriptorSetLayout);
}

ResourceHandle VulkanRenderBackend::createVulkanDescriptorPool(const char* debugName, const DescriptorPoolDesc& desc)
{
	ENGINE_ASSERT(debugName);

	VulkanDescriptorPool vulkanDescriptorPool;
	
	static constexpr uint32_t kMaxDescriptorSetsPerPool = 64;

	for (const DescriptorPoolSize& poolSize : desc.descriptorCounts)
	{
		vulkanDescriptorPool.descriptorPoolSizes.push_back(VkDescriptorPoolSize{ ConvertDescriptorType(poolSize.descriptorType), poolSize.descriptorCount});
	}

	VkDescriptorPoolCreateInfo descriptorPoolInfo
	{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.maxSets = kMaxDescriptorSetsPerPool,
		.poolSizeCount = (uint32_t)vulkanDescriptorPool.descriptorPoolSizes.size(),
		.pPoolSizes = vulkanDescriptorPool.descriptorPoolSizes.data(),
	};

	VK_ASSERT_SUCCESS(vkCreateDescriptorPool(m_VulkanContext.device, &descriptorPoolInfo, nullptr, &vulkanDescriptorPool.descriptorPool));

	m_VulkanContext.setDebugName(vulkanDescriptorPool.descriptorPool, debugName);

	return m_descriptorPoolManager.add(vulkanDescriptorPool);
}

ResourceHandle VulkanRenderBackend::createVulkanDescriptorSet(const char* debugName, DescriptorSet& descriptorSet)
{
	ENGINE_ASSERT(debugName);

	VulkanDescriptorSet vulkanDescriptorSet;

	if (not descriptorSet.getLayout().gfxApiResourceHandle.isValid())
	{
		std::string layoutDebugName = std::string(debugName) + " Descriptor Set Layout";
		descriptorSet.getLayout().gfxApiResourceHandle = createVulkanDescriptorSetLayout(layoutDebugName.c_str(), descriptorSet.getLayout());
	}
	
	VulkanDescriptorSetLayout* pVulkanDescriptorSetLayout = m_descriptorSetLayoutManager.getPtrToResource(descriptorSet.getLayout().gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanDescriptorSetLayout);

	/* Create the descriptor pool for this descriptor set with the appropriate size per descriptor */
	DescriptorPoolDesc poolDesc;
	std::array<uint32_t, static_cast<size_t>(DescriptorType::COUNT)> descriptorCountPerType{ 0 };
	for (size_t bindingIdx = 0; bindingIdx < descriptorSet.getLayout().bindings.size(); bindingIdx++)
	{
		descriptorCountPerType[(size_t)descriptorSet.getLayout().bindings[bindingIdx].descriptorType] += descriptorSet.getLayout().bindings[bindingIdx].descriptorCount;
	}

	for (size_t i = 0; i < descriptorCountPerType.size(); i++)
	{
		if (descriptorCountPerType[i] > 0)
		{
			poolDesc.descriptorCounts.push_back({ static_cast<DescriptorType>(i), descriptorCountPerType[i]});
		}
	}

	std::string poolDebugName = std::string(debugName) + " Descriptor Pool";

	ResourceHandle vulkanDescriptorPoolHandle = createVulkanDescriptorPool(poolDebugName.c_str(), poolDesc);

	VkDescriptorSetAllocateInfo descriptorSetAllocateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = m_descriptorPoolManager.getPtrToResource(vulkanDescriptorPoolHandle)->descriptorPool,
		.descriptorSetCount = 1u,
		.pSetLayouts = &pVulkanDescriptorSetLayout->descriptorSetLayout,
	};

	VK_ASSERT_SUCCESS(vkAllocateDescriptorSets(m_VulkanContext.device, &descriptorSetAllocateInfo, &vulkanDescriptorSet.descriptorSet));

	m_VulkanContext.setDebugName(vulkanDescriptorSet.descriptorSet, debugName);

	return m_descriptorSetManager.add(vulkanDescriptorSet);
}

void VulkanRenderBackend::updateVulkanDescriptorSet(const VulkanDescriptorSet& vulkanDescriptorSet, const DescriptorSet& descriptorSet)
{
	// One for each binding in this descriptor set
	std::vector<VkWriteDescriptorSet> writeDescriptorSets{};
	const size_t numBindings = descriptorSet.getLayout().bindings.size();
	writeDescriptorSets.resize(numBindings);
	for (size_t bindingIdx = 0; bindingIdx < numBindings; bindingIdx++)
	{
		// Descriptor infos for this binding
		std::vector<VkDescriptorBufferInfo> currBindingBufferDescriptorsInfos;
		std::vector<VkDescriptorImageInfo> currBindingImageDescriptorsInfos;

		const DescriptorBinding& currBinding = descriptorSet.getLayout().bindings[bindingIdx];

		if (currBinding.descriptorCount > 0)
		{
			VkWriteDescriptorSet& writeDescriptorBindingData = writeDescriptorSets[bindingIdx];

			writeDescriptorBindingData =
			{
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = vulkanDescriptorSet.descriptorSet,
				.dstBinding = currBinding.bindingNumber,
				.dstArrayElement = 0,
				.descriptorCount = static_cast<uint32_t>(currBinding.descriptorCount),
				.descriptorType = ConvertDescriptorType(currBinding.descriptorType),
			};

			if (currBinding.descriptorType == DescriptorType::UNIFORM_BUFFER || currBinding.descriptorType == DescriptorType::STORAGE_BUFFER)
			{
				for (size_t i = 0; i < currBinding.descriptorCount; i++)
				{
					const BufferDescriptor& bufferDescriptor = descriptorSet.getBufferDescriptor(currBinding.bindingNumber, i);
					VulkanBuffer const* pVulkanBuffer = m_bufferManager.getPtrToConstResource(bufferDescriptor.bufferHandle);
					ENGINE_ASSERT(pVulkanBuffer);
					currBindingBufferDescriptorsInfos.emplace_back(
						VkDescriptorBufferInfo
						{
							.buffer = pVulkanBuffer->buffer,
							.offset = bufferDescriptor.offset,
							.range = bufferDescriptor.range,
						}
						);
				}
				writeDescriptorBindingData.pBufferInfo = currBindingBufferDescriptorsInfos.data();
			}
			else if (currBinding.descriptorType == DescriptorType::COMBINED_IMAGE_SAMPLER || currBinding.descriptorType == DescriptorType::STORAGE_IMAGE)
			{
				for (size_t i = 0; i < currBinding.descriptorCount; i++)
				{
					ImageDescriptor const * pImageDescriptor = &descriptorSet.getImageDescriptor(currBinding.bindingNumber, i);

					if (pImageDescriptor->imageHandle.isValid() == false)
					{
						pImageDescriptor = &defaultImageDescriptor;
					}

					//LOG_INFO("{} {}", pImageDescriptor->imageHandle.index, pImageDescriptor->imageHandle.magicNumber);

					VulkanTexture const* pVulkanTexture = m_textureManager.getPtrToConstResource(pImageDescriptor->imageHandle);
					ENGINE_ASSERT(pVulkanTexture);

					VulkanSampler const* pVulkanSampler = static_cast<VulkanSampler const*>(getApiSampler(pImageDescriptor->sampler));

					VkSampler sampler = VK_NULL_HANDLE;

					if (currBinding.descriptorType == DescriptorType::COMBINED_IMAGE_SAMPLER)
					{
						sampler = pVulkanSampler->sampler;
					}

					VkDescriptorImageInfo vkImageDescriptor
					{
						.sampler = sampler,
						.imageLayout = ConvertImageLayout(pImageDescriptor->imageLayout),
					};

					if (pImageDescriptor->mipLevel == -1)
					{
						vkImageDescriptor.imageView = pVulkanTexture->imageView;
					}
					else
					{
						vkImageDescriptor.imageView = pVulkanTexture->mipLevelImageView[pImageDescriptor->mipLevel];
					}

					currBindingImageDescriptorsInfos.push_back(vkImageDescriptor);
				}
				writeDescriptorBindingData.pImageInfo = currBindingImageDescriptorsInfos.data();
			}
			else
			{
				ENGINE_ASSERT_NOT_IMPLEMENTED();
			}

			vkUpdateDescriptorSets(m_VulkanContext.device, 1, &writeDescriptorBindingData, 0, VK_NULL_HANDLE);
		}


	}
}

void VulkanRenderBackend::createBuffer(Buffer& buffer, const void* initialData, size_t initialDataSize)
{
	if (initialData != nullptr && !!(buffer.desc.usageFlags & BufferDesc::Usage::TRANSFER_DST) == false)
	{
		// Created buffer will be a copy destination but user forgot to add TRANSFER_DST as usage
		buffer.desc.usageFlags = static_cast<BufferDesc::Usage>(buffer.desc.usageFlags | BufferDesc::Usage::TRANSFER_DST);
	}

	buffer.gfxApiResourceHandle = createVulkanBuffer(buffer.debugName, buffer.desc);
	VulkanBuffer* pVulkanBuffer = m_bufferManager.getPtrToResource(buffer.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanBuffer);

	if ((buffer.desc.memoryTypeFlags & MemoryType::MEMORY_TYPE_HOST_VISIBLE) == MemoryType::MEMORY_TYPE_HOST_VISIBLE)
	{
		mapBuffer(buffer, 0, VK_WHOLE_SIZE);
	}

	if (initialData != nullptr)
	{
		// Create and initiliaze staging buffer
		Buffer stagingBuffer;
		stagingBuffer.debugName = "Buffer Staging Buffer";
		stagingBuffer.desc.sizeBytes = initialDataSize;
		stagingBuffer.desc.usageFlags = BufferDesc::Usage::TRANSFER_SRC;
		stagingBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;

		stagingBuffer.gfxApiResourceHandle = createVulkanBuffer(stagingBuffer.debugName, stagingBuffer.desc);
		VulkanBuffer * pVulkanStagingBuffer = m_bufferManager.getPtrToResource(stagingBuffer.gfxApiResourceHandle);
		ENGINE_ASSERT(pVulkanStagingBuffer);

		void* stagingBufferPtr = mapBuffer(stagingBuffer, 0, VK_WHOLE_SIZE);
		memcpy(stagingBufferPtr, initialData, initialDataSize);
		unmapBuffer(stagingBuffer);

		// Copy to device local buffer
		copyBuffer(stagingBuffer, buffer, 0, 0, initialDataSize);
	}
}

bool VulkanRenderBackend::createShader(Shader& shader)
{
	if (not m_shaderManager.exists(shader.gfxApiResourceHandle))
	{
		shader.gfxApiResourceHandle = createVulkanShaderModule(shader.debugName, shader.desc);

		if (not shader.gfxApiResourceHandle.isValid())
		{
			LOG_INFO("Failed to create shader module for {} ", shader.desc.shaderFilename);
			return false;
		}
	}
	else
	{
		LOG_INFO("Shader named {} : already exists.", shader.debugName);
	}
	
	return true;
}

CommandBuffer VulkanRenderBackend::beginFrameCommandBuffer(QueueFamily queueFamily)
{
	ENGINE_ASSERT(queueFamily < QueueFamily::QF_COUNT);

	Frame& frame = getCurrentFrame();

	CommandBuffer cmdBuffer;

	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[queueFamily];

	/* Make sure the next command buffer to be recorded is available */
	VkResult result = vkWaitForFences(m_VulkanContext.device, 1, &frame.cmdBufferCompletedExecutionFence[familyIndex], VK_TRUE, UINT64_MAX);
	ENGINE_ASSERT(VK_SUCCESS == result);
	/* Fence must be in an unsignaled state */
	result = vkResetFences(m_VulkanContext.device, 1, &frame.cmdBufferCompletedExecutionFence[familyIndex]);
	ENGINE_ASSERT(VK_SUCCESS == result);
	cmdBuffer.gfxApiObjectPtr = &frame.cmdBuffer[familyIndex];

	VkCommandBufferBeginInfo beginInfo = {};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	VK_ASSERT_SUCCESS(vkBeginCommandBuffer(frame.cmdBuffer[familyIndex], &beginInfo));

	return cmdBuffer;
}

void VulkanRenderBackend::submitFrameCommandBuffer(QueueFamily queueFamily)
{
	ENGINE_ASSERT(queueFamily < QueueFamily::QF_COUNT);

	Frame& frame = getCurrentFrame();

	VkImageMemoryBarrier transitionToPresent = {};
	transitionToPresent.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	transitionToPresent.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	transitionToPresent.dstAccessMask = 0;
	transitionToPresent.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	transitionToPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	transitionToPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToPresent.image = m_vkSwapchain->images[m_vkSwapchain->acquiredImageIndex];
	transitionToPresent.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	transitionToPresent.subresourceRange.baseMipLevel = 0;
	transitionToPresent.subresourceRange.levelCount = 1;
	transitionToPresent.subresourceRange.baseArrayLayer = 0;
	transitionToPresent.subresourceRange.layerCount = 1;
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[queueFamily];

	VkCommandBuffer& cmdBuffer = frame.cmdBuffer[familyIndex];

	vkCmdPipelineBarrier(cmdBuffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE, 1, &transitionToPresent);

	vkEndCommandBuffer(cmdBuffer);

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

	vkQueueSubmit(m_VulkanContext.queue[queueFamily], 1, &submitInfo, frame.cmdBufferCompletedExecutionFence[familyIndex]);

	if (m_isRenderingToSwapchain)
	{
		presentSwapchainImage();
	}

	++m_SubmittedFramesCount;
	m_CurrentFrameIndex = (m_CurrentFrameIndex + 1) % NUM_FRAMES_IN_FLIGHT;
}

void VulkanRenderBackend::acquireNextSwapchainImage()
{
	Frame& frame = getCurrentFrame();
	
	VkResult result = VK_ERROR_UNKNOWN;
	VK_ASSERT_SUCCESS(result = vkAcquireNextImageKHR(m_VulkanContext.device, m_vkSwapchain->swapchain, UINT64_MAX, frame.imageAcquiredSemaphore, VK_NULL_HANDLE, &m_vkSwapchain->acquiredImageIndex));
	swapchain->currentImageIndex = m_vkSwapchain->acquiredImageIndex;

	VkImageMemoryBarrier transitionToColorAttachment = {};
	transitionToColorAttachment.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	transitionToColorAttachment.srcAccessMask = VK_ACCESS_NONE;
	transitionToColorAttachment.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	transitionToColorAttachment.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;	// oldLayout as undefined as we don't need to preserve image content
	transitionToColorAttachment.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	transitionToColorAttachment.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToColorAttachment.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	transitionToColorAttachment.image = m_vkSwapchain->images[m_vkSwapchain->acquiredImageIndex];
	transitionToColorAttachment.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	transitionToColorAttachment.subresourceRange.baseMipLevel = 0;
	transitionToColorAttachment.subresourceRange.levelCount = 1;
	transitionToColorAttachment.subresourceRange.baseArrayLayer = 0;
	transitionToColorAttachment.subresourceRange.layerCount = 1;

	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];
	vkCmdPipelineBarrier(getCurrentFrame().cmdBuffer[familyIndex], VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE, 1, &transitionToColorAttachment);
}

void VulkanRenderBackend::presentSwapchainImage()
{
	Frame& frame = getCurrentFrame();

	VkPresentInfoKHR presentInfo = {};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &frame.queueSubmitSemaphore;
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &m_vkSwapchain->swapchain;
	presentInfo.pImageIndices = &m_vkSwapchain->acquiredImageIndex;

	VkResult result = vkQueuePresentKHR(m_VulkanContext.queue[QueueFamily::QF_GRAPHICS], &presentInfo);

	/* Swapchain images no longer match native surface properties */
	if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		/* Need to recreate the swapchain images */
		vkDeviceWaitIdle(m_VulkanContext.device);
		createSwapchain(*swapchain.get(), nullptr);
	}
}

void VulkanRenderBackend::beginRenderPass(const std::span<RenderPassAttachment>& attachments)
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
		const VulkanTexture* pVulkanTexture = m_textureManager.getPtrToConstResource(attachment.texture.gfxApiResourceHandle);
		ENGINE_ASSERT(pVulkanTexture);

		VkRenderingAttachmentInfo attachmentInfo = {};
		attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		attachmentInfo.imageView = pVulkanTexture->imageView;
		attachmentInfo.loadOp = ConvertLoadOp(attachment.loadOp);
		attachmentInfo.storeOp = ConvertStoreOp(attachment.storeOp);

		if (attachment.type == RenderPassAttachment::Type::COLOR_ATTACHMENT)
		{
			attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

			attachmentInfo.clearValue.color.float32[0] = attachment.clearValue[0];
			attachmentInfo.clearValue.color.float32[1] = attachment.clearValue[1];
			attachmentInfo.clearValue.color.float32[2] = attachment.clearValue[2];
			attachmentInfo.clearValue.color.float32[3] = attachment.clearValue[3];

			colorAttachments[numColorAttachments++] = attachmentInfo;
		}
		else if (attachment.type == RenderPassAttachment::Type::DEPTH_ATTACHMENT)
		{
			depthAttachment = attachmentInfo;
			depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
			depthAttachment.clearValue.depthStencil.depth = attachment.depthClearValue;
			hasDepthAttachment = true;
		}
		else if (attachment.type == RenderPassAttachment::Type::DEPTH_STENCIL_ATTACHMENT)
		{
			depthAttachment = attachmentInfo;
			stencilAttachment = attachmentInfo;

			depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
			depthAttachment.clearValue.depthStencil.depth = attachment.depthClearValue;
			hasDepthAttachment = true;

			stencilAttachment.imageLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL;
			stencilAttachment.clearValue.depthStencil.stencil = attachment.stencilClearValue;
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
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];
	vkCmdBeginRendering(getCurrentFrame().cmdBuffer[familyIndex], &renderingInfo);
}

void VulkanRenderBackend::beginRenderPassSwapchain()
{
	m_isRenderingToSwapchain = true;

	acquireNextSwapchainImage();

	VkRenderingInfo renderingInfo = {};
	renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderingInfo.renderArea.offset.x = 0;
	renderingInfo.renderArea.offset.y = 0;
	renderingInfo.renderArea.extent.width = m_vkSwapchain->width;
	renderingInfo.renderArea.extent.height = m_vkSwapchain->height;
	renderingInfo.layerCount = 1;
	renderingInfo.viewMask = 0;

	VkRenderingAttachmentInfo attachmentInfo = {};
	attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	attachmentInfo.imageView = m_vkSwapchain->imageViews[m_vkSwapchain->acquiredImageIndex];
	attachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	attachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	attachmentInfo.clearValue.color.float32[0] = 1.0f;
	attachmentInfo.clearValue.color.float32[1] = 1.0f;
	attachmentInfo.clearValue.color.float32[2] = 1.0f;
	attachmentInfo.clearValue.color.float32[3] = 1.0f;

	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &attachmentInfo;

	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];

	vkCmdBeginRendering(getCurrentFrame().cmdBuffer[familyIndex], &renderingInfo);
}

void VulkanRenderBackend::endRenderPass()
{
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];

	vkCmdEndRendering(getCurrentFrame().cmdBuffer[familyIndex]);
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

	VulkanTexture * pVulkanTexture = m_textureManager.getPtrToResource(texture.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanTexture);

	VkImageMemoryBarrier barrier = {};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.pNext = VK_NULL_HANDLE;
	barrier.srcAccessMask = GetAccessTypeFromLayout(oldLayout);
	barrier.dstAccessMask = GetAccessTypeFromLayout(newLayout);
	barrier.oldLayout = oldLayout;
	barrier.newLayout = newLayout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = pVulkanTexture->image;
	barrier.subresourceRange.aspectMask = ConvertImageAspect(texture.desc.imageAspect);
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;

	VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);
	vkCmdPipelineBarrier(*pVkCmdBuffer, GetPipelineStageFromLayout(oldLayout), GetPipelineStageFromLayout(newLayout), 0, 0, VK_NULL_HANDLE, 0, VK_NULL_HANDLE, 1, &barrier);
	pVulkanTexture->imageLayout = newLayout;
	texture.desc.imageLayout = newImageLayout;
}

void VulkanRenderBackend::addExecutionDependency(CommandBuffer& cmdBuffer, PipelineStage srcStage, PipelineStage dstStage)
{
	VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VkMemoryBarrier2 executionDependency = {};
	executionDependency.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
	executionDependency.srcStageMask = ConvertPipelineStage(srcStage);
	executionDependency.dstStageMask = ConvertPipelineStage(dstStage);
	executionDependency.srcAccessMask = 0;
	executionDependency.dstAccessMask = 0;

	VkDependencyInfo dependencyInfo = {};
	dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	dependencyInfo.memoryBarrierCount = 1u;
	dependencyInfo.pMemoryBarriers = &executionDependency;

	vkCmdPipelineBarrier2(*pVkCmdBuffer, &dependencyInfo);
}

void VulkanRenderBackend::waitIdleGPU()
{
	ENGINE_ASSERT(m_VulkanContext.device);
	VkResult result = vkDeviceWaitIdle(m_VulkanContext.device);
	ENGINE_ASSERT(VK_SUCCESS == result);
}

void VulkanRenderBackend::bindPipeline(const CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);
	const VkCommandBuffer vkCmdBuffer = *pVkCmdBuffer;
	VulkanGraphicsPipeline * pVulkanGfxPipeline = m_graphicsPipelineManager.getPtrToResource(graphicsPipeline.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanGfxPipeline);

	vkCmdBindPipeline(*pVkCmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pVulkanGfxPipeline->pipeline);
}

void VulkanRenderBackend::bindPipeline(const CommandBuffer& cmdBuffer, const ComputePipeline& computePipeline)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);
	const VkCommandBuffer vkCmdBuffer = *pVkCmdBuffer;
	VulkanComputePipeline* pVulkanComputePipeline = m_computePipelineManager.getPtrToResource(computePipeline.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanComputePipeline);

	vkCmdBindPipeline(*pVkCmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pVulkanComputePipeline->pipeline);
}

bool VulkanRenderBackend::recompileShader(Shader& shader)
{
	VulkanShader* pVulkanShader = m_shaderManager.getPtrToResource(shader.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanShader);
	std::vector<uint32_t> spirvBytecode = ShaderCompiler::compileHLSLtoSPIRV(shader.desc.shaderFilename, shader.desc.stage);

	if (not spirvBytecode.empty())
	{
		VkShaderModule module;

		VkShaderModuleCreateInfo moduleCreateInfo =
		{
			.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
			.flags = 0,
			.codeSize = spirvBytecode.size() * sizeof(uint32_t),
			.pCode = spirvBytecode.data(),
		};

		VK_ASSERT_SUCCESS(vkCreateShaderModule(m_VulkanContext.device, &moduleCreateInfo, nullptr, &module));

		pVulkanShader->stageInfo.module = module;

		return true;
	}

	return false;
}

void VulkanRenderBackend::bindVertexBuffer(const CommandBuffer& cmdBuffer, const Buffer& vertexBuffer)
{
	ENGINE_ASSERT((vertexBuffer.desc.usageFlags & BufferDesc::VERTEX_BUFFER) == BufferDesc::VERTEX_BUFFER);
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VulkanBuffer * pVulkanBuffer = m_bufferManager.getPtrToResource(vertexBuffer.gfxApiResourceHandle);

	VkDeviceSize offset = 0;
	vkCmdBindVertexBuffers(*pVkCmdBuffer, 0, 1, &pVulkanBuffer->buffer, &offset);
}

void VulkanRenderBackend::bindIndexBuffer(const CommandBuffer& cmdBuffer, const Buffer& indexBuffer)
{
	ENGINE_ASSERT((indexBuffer.desc.usageFlags & BufferDesc::INDEX_BUFFER) == BufferDesc::INDEX_BUFFER);
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VulkanBuffer* pVulkanBuffer = m_bufferManager.getPtrToResource(indexBuffer.gfxApiResourceHandle);

	VkDeviceSize offset = 0;
	VkIndexType indexType = VK_INDEX_TYPE_UINT32;

	vkCmdBindIndexBuffer(*pVkCmdBuffer, pVulkanBuffer->buffer, offset, indexType);
}

void VulkanRenderBackend::bindDescriptorSet(const CommandBuffer& cmdBuffer, uint32_t setIndex, const GraphicsPipeline& graphicsPipeline, const DescriptorSet& descriptorSet)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VulkanGraphicsPipeline* pVulkanGfxPipeline = m_graphicsPipelineManager.getPtrToResource(graphicsPipeline.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanGfxPipeline);

	VulkanDescriptorSet* pVulkanDescriptorSet = m_descriptorSetManager.getPtrToResource(descriptorSet.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanDescriptorSet);

	vkCmdBindDescriptorSets(*pVkCmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pVulkanGfxPipeline->pipelineLayout, setIndex, 1, &pVulkanDescriptorSet->descriptorSet, 0, nullptr);
}

void VulkanRenderBackend::bindDescriptorSet(const CommandBuffer& cmdBuffer, uint32_t setIndex, const ComputePipeline& graphicsPipeline, const DescriptorSet& descriptorSet)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VulkanComputePipeline* pVulkanComputePipeline = m_computePipelineManager.getPtrToResource(graphicsPipeline.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanComputePipeline);

	VulkanDescriptorSet* pVulkanDescriptorSet = m_descriptorSetManager.getPtrToResource(descriptorSet.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanDescriptorSet);

	vkCmdBindDescriptorSets(*pVkCmdBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pVulkanComputePipeline->pipelineLayout, setIndex, 1, &pVulkanDescriptorSet->descriptorSet, 0, nullptr);
}

void VulkanRenderBackend::draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance)
{
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];

	vkCmdDraw(getCurrentFrame().cmdBuffer[familyIndex], vertexCount, instanceCount, firstVertex, firstInstance);
}

void VulkanRenderBackend::drawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, uint32_t firstInstance)
{
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];

	vkCmdDrawIndexed(getCurrentFrame().cmdBuffer[familyIndex], indexCount, instanceCount, firstIndex, 0, firstInstance);
}

void VulkanRenderBackend::dispatch(const CommandBuffer& cmdBuffer, uint32_t numWorkgroupsX, uint32_t numWorkgroupsY, uint32_t numWorkgroupsZ)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);
	vkCmdDispatch(*pVkCmdBuffer, numWorkgroupsX, numWorkgroupsX, numWorkgroupsX);
}

void VulkanRenderBackend::createGraphicsPipeline(GraphicsPipeline& graphicsPipeline, const RenderPassDesc& renderPassDesc)
{
	graphicsPipeline.gfxApiResourceHandle = createVulkanGraphicsPipeline(graphicsPipeline.debugName, graphicsPipeline.desc, renderPassDesc);
}

void VulkanRenderBackend::createComputePipeline(ComputePipeline& computePipeline)
{
	computePipeline.gfxApiResourceHandle = createVulkanComputePipeline(computePipeline.debugName, computePipeline.desc);
}

void VulkanRenderBackend::createDescriptorSet(DescriptorSet& descriptorSet)
{
	descriptorSet.gfxApiResourceHandle = createVulkanDescriptorSet(descriptorSet.debugName, descriptorSet);
}

void VulkanRenderBackend::updateDescriptorSet(DescriptorSet& descriptorSet)
{
	VulkanDescriptorSet* pVulkanDescriptorSet = m_descriptorSetManager.getPtrToResource(descriptorSet.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanDescriptorSet);
	updateVulkanDescriptorSet(*pVulkanDescriptorSet, descriptorSet);
}

void VulkanRenderBackend::getOrCreateSampler(Sampler& sampler)
{
	Hash<Sampler> hash(sampler);

	static std::unordered_map<HashValue, ResourceHandle> cachedTextureSampler;

	if (cachedTextureSampler.find(hash.value) == cachedTextureSampler.end())
	{
		sampler.gfxApiResourceHandle = createVulkanSampler(sampler.debugName, sampler.desc);
		cachedTextureSampler[hash.value] = sampler.gfxApiResourceHandle;
	}
	else
	{
		sampler.gfxApiResourceHandle = cachedTextureSampler.at(hash.value);
	}
}

void const * VulkanRenderBackend::getApiTexture(const Texture& texture)
{
	return m_textureManager.getPtrToConstResource(texture.gfxApiResourceHandle);
}

void const* VulkanRenderBackend::getApiSampler(const Sampler& sampler)
{
	return m_samplerManager.getPtrToConstResource(sampler.gfxApiResourceHandle);
}

void VulkanRenderBackend::setViewports(uint32_t viewportCount, const ViewportDesc viewportDescs[MAX_VIEWPORTS])
{
	ENGINE_ASSERT(viewportCount <= MAX_VIEWPORTS);
	static const bool flipY = false;
	VkViewport viewports[MAX_VIEWPORTS];
	for (uint32_t i = 0; i < viewportCount; i++)
	{
		viewports[i].x = viewportDescs[i].upperLeftX;
		viewports[i].y = viewportDescs[i].upperLeftY;
		viewports[i].width = viewportDescs[i].width;
		viewports[i].height = viewportDescs[i].height;
		viewports[i].minDepth = viewportDescs[i].minDepth;
		viewports[i].maxDepth = viewportDescs[i].maxDepth;
	}
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];

	vkCmdSetViewport(getCurrentFrame().cmdBuffer[familyIndex], 0, viewportCount, viewports);
}

void VulkanRenderBackend::setScissors(uint32_t scissorCount, const Rect scissorDescs[MAX_SCISSORS])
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
	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS];

	vkCmdSetScissor(getCurrentFrame().cmdBuffer[familyIndex], 0, scissorCount, scissors);
}

void VulkanRenderBackend::setPolygonMode(const CommandBuffer& cmdBuffer, PolygonMode polygonMode)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);
	m_VulkanContext.fpCmdSetPolygonModeEXT(*pVkCmdBuffer, ConvertPolygonMode(polygonMode));
}

void VulkanRenderBackend::pushConstants(const CommandBuffer& cmdBuffer, const GraphicsPipeline& pipeline, ShaderStage shaderStages, uint32_t offsetPushConstantRange, uint32_t sizePushConstantRange, void* pushConstantDataPtr)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VulkanGraphicsPipeline* pVulkanGfxPipeline = m_graphicsPipelineManager.getPtrToResource(pipeline.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanGfxPipeline);

	vkCmdPushConstants(*pVkCmdBuffer, pVulkanGfxPipeline->pipelineLayout, ConvertShaderStageFlags(shaderStages), offsetPushConstantRange, sizePushConstantRange, pushConstantDataPtr);
}

void VulkanRenderBackend::pushConstants(const CommandBuffer& cmdBuffer, const ComputePipeline& pipeline, ShaderStage shaderStages, uint32_t offsetPushConstantRange, uint32_t sizePushConstantRange, void const * pushConstantDataPtr)
{
	const VkCommandBuffer* pVkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
	ENGINE_ASSERT(pVkCmdBuffer);

	VulkanComputePipeline* pVulkanComputePipeline = m_computePipelineManager.getPtrToResource(pipeline.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanComputePipeline);

	vkCmdPushConstants(*pVkCmdBuffer, pVulkanComputePipeline->pipelineLayout, ConvertShaderStageFlags(shaderStages), offsetPushConstantRange, sizePushConstantRange, pushConstantDataPtr);
}

VulkanContext VulkanRenderBackend::getVulkanContext()
{
	ENGINE_ASSERT(isVulkanContextCreated);
	return m_VulkanContext;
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
		.apiVersion = m_VulkanContext.VK_API_VERSION,
	};

	std::vector<const char*> instanceLayers;
	std::vector<const char*> instanceExtensions;

	bool success = m_VulkanContext.setInstanceExtensionsAndLayers(instanceLayers, instanceExtensions);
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

	VK_ASSERT_SUCCESS(result = vkCreateInstance(&instanceCreateInfo, nullptr, &m_VulkanContext.instance));

	/* VkPhysicalDevice */
	std::unordered_set<std::string> supportedPhysicalDeviceExtensions;
	std::vector<const char*> physicalDeviceExtensions;
	uint32_t physicalDeviceCount = 1;
	result = vkEnumeratePhysicalDevices(m_VulkanContext.instance, &physicalDeviceCount, &m_VulkanContext.physicalDevice);
	ENGINE_ASSERT(result == VK_SUCCESS || result == VK_INCOMPLETE);

	/* Properties, Extensions */
	vkGetPhysicalDeviceProperties(m_VulkanContext.physicalDevice, &m_VulkanContext.physicalDeviceProperties);
	m_VulkanContext.limits = m_VulkanContext.physicalDeviceProperties.limits;
	vkGetPhysicalDeviceMemoryProperties(m_VulkanContext.physicalDevice, &m_VulkanContext.physicalDeviceMemoryProperties);

	/* Extensions */
	uint32_t supportedExtensionsCount = 0;
	vkEnumerateDeviceExtensionProperties(m_VulkanContext.physicalDevice, nullptr, &supportedExtensionsCount, nullptr);
	std::vector<VkExtensionProperties> supportedExtensionsProperties(supportedExtensionsCount);

	if (vkEnumerateDeviceExtensionProperties(m_VulkanContext.physicalDevice, nullptr, &supportedExtensionsCount, &supportedExtensionsProperties.front()) == VK_SUCCESS)
	{
		for (VkExtensionProperties& extProp : supportedExtensionsProperties)
		{
			supportedPhysicalDeviceExtensions.insert(extProp.extensionName);
		}
	}

	m_VulkanContext.setPhysicalDeviceExtensions(supportedPhysicalDeviceExtensions, physicalDeviceExtensions);

	/* Features */
	m_VulkanContext.physicalDeviceFeatures = {};
	m_VulkanContext.physicalDeviceFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	vkGetPhysicalDeviceFeatures2(m_VulkanContext.physicalDevice, &m_VulkanContext.physicalDeviceFeatures);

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
	multiviewFeature.pNext = &dynamicState3Feature;
	multiviewFeature.multiview = VK_TRUE;

	/* Extended dynamic state 3*/
	dynamicState3Feature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT;
	dynamicState3Feature.extendedDynamicState3PolygonMode = VK_TRUE;
	dynamicState3Feature.pNext = &sync2Feature;
	/* Synchronization 2 */
	sync2Feature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES;
	sync2Feature.synchronization2 = VK_TRUE;
	sync2Feature.pNext = VK_NULL_HANDLE;

	/* Depth clamp */
	if (m_VulkanContext.physicalDeviceFeatures.features.depthClamp == VK_TRUE)
	{
		depthClampFeature.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_EXT;
		depthClampFeature.pNext = VK_NULL_HANDLE;
		depthClampFeature.depthClampZeroOne = VK_TRUE;
		sync2Feature.pNext = &depthClampFeature;
	}


	m_VulkanContext.physicalDeviceFeatures.pNext = &descriptorIndexingFeature;

	/* VkDevice, VkQueue */
	uint32_t queueFamilyCount = 0;
	std::vector<VkQueueFamilyProperties> queueFamilyProperties;
	vkGetPhysicalDeviceQueueFamilyProperties(m_VulkanContext.physicalDevice, &queueFamilyCount, nullptr);
	queueFamilyProperties.resize(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(m_VulkanContext.physicalDevice, &queueFamilyCount, queueFamilyProperties.data());

	int32_t queueIndex = m_VulkanContext.getQueueFamilyIndex(VK_QUEUE_GRAPHICS_BIT, queueFamilyProperties);
	ENGINE_ASSERT(queueIndex != -1);
	m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS] = queueIndex;

	queueIndex = m_VulkanContext.getQueueFamilyIndex(VK_QUEUE_COMPUTE_BIT, queueFamilyProperties);
	ENGINE_ASSERT(queueIndex != -1);
	m_VulkanContext.queueFamilyIndices[QueueFamily::QF_COMPUTE] = queueIndex;

	queueIndex = m_VulkanContext.getQueueFamilyIndex(VK_QUEUE_TRANSFER_BIT, queueFamilyProperties);
	ENGINE_ASSERT(queueIndex != -1);
	m_VulkanContext.queueFamilyIndices[QueueFamily::QF_TRANSFER] = queueIndex;

	VkDeviceQueueCreateInfo queueCreateInfo[QueueFamily::QF_COUNT] = {};
	for (int i = 0; i < QueueFamily::QF_COUNT; i++)
	{
		queueCreateInfo[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo[i].pQueuePriorities = &m_VulkanContext.defaultQueuePriority;
		queueCreateInfo[i].queueCount = 1u;
		queueCreateInfo[i].queueFamilyIndex = m_VulkanContext.queueFamilyIndices[i];
	}

	VkDeviceCreateInfo deviceCreateInfo =
	{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &m_VulkanContext.physicalDeviceFeatures,
		.flags = 0,
		.queueCreateInfoCount = QueueFamily::QF_COUNT,
		.pQueueCreateInfos = queueCreateInfo,
		.enabledExtensionCount = (uint32_t)physicalDeviceExtensions.size(),
		.ppEnabledExtensionNames = physicalDeviceExtensions.data(),
		.pEnabledFeatures = nullptr,
	};

	VK_ASSERT_SUCCESS(result = vkCreateDevice(m_VulkanContext.physicalDevice, &deviceCreateInfo, nullptr, &m_VulkanContext.device));

	if (result == VK_SUCCESS)
	{
		vkGetDeviceQueue(m_VulkanContext.device, m_VulkanContext.queueFamilyIndices[QueueFamily::QF_GRAPHICS], 0, &m_VulkanContext.queue[QueueFamily::QF_GRAPHICS]);
		vkGetDeviceQueue(m_VulkanContext.device, m_VulkanContext.queueFamilyIndices[QueueFamily::QF_COMPUTE], 0, &m_VulkanContext.queue[QueueFamily::QF_COMPUTE]);
		vkGetDeviceQueue(m_VulkanContext.device, m_VulkanContext.queueFamilyIndices[QueueFamily::QF_TRANSFER], 0, &m_VulkanContext.queue[QueueFamily::QF_TRANSFER]);
	}

	m_VulkanContext.loadFunctionPointers();

#ifdef ENGINE_DEBUG_BUILD
	result = m_VulkanContext.fpCreateDebugUtilsMessengerEXT(m_VulkanContext.instance, &debugUtilsCreateInfo, nullptr, &m_VulkanContext.debugUtilsMessenger);
#endif

	return result == VK_SUCCESS;
}

void VulkanRenderBackend::createSingleUseCmdBuffers()
{
	for (int queueFamily = 0; queueFamily < QueueFamily::QF_COUNT; queueFamily++)
	{
		const uint32_t queueFamilyIndex = m_VulkanContext.queueFamilyIndices[queueFamily];
		VkCommandPoolCreateInfo poolCreateInfo = {};
		poolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolCreateInfo.queueFamilyIndex = queueFamilyIndex;
		poolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		VkResult result = vkCreateCommandPool(m_VulkanContext.device, &poolCreateInfo, nullptr, &singleUseCmdBufferPool[queueFamilyIndex]);
		ENGINE_ASSERT(VK_SUCCESS == result);
		pushToDeletionQueue([=]() { vkDestroyCommandPool(m_VulkanContext.device, singleUseCmdBufferPool[queueFamilyIndex], nullptr); });

		VkCommandBufferAllocateInfo allocInfo = {};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = 1;
		allocInfo.commandPool = singleUseCmdBufferPool[queueFamilyIndex];
		result = vkAllocateCommandBuffers(m_VulkanContext.device, &allocInfo, &singleUseCmdBuffer[queueFamilyIndex]);
		ENGINE_ASSERT(VK_SUCCESS == result);
	}

	VkFenceCreateInfo fenceInfo = 
	{
		.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
		.flags = 0,
	};
	VK_ASSERT_SUCCESS(vkCreateFence(m_VulkanContext.device, &fenceInfo, nullptr, &singleUseCmdBufferFence));
	pushToDeletionQueue([=]() { vkDestroyFence(m_VulkanContext.device, singleUseCmdBufferFence, nullptr); });
}

void VulkanRenderBackend::beginSingleUseCommandBuffer(CommandBuffer& cmdBuffer, QueueFamily queueFamily)
{
	VkCommandBufferBeginInfo beginInfo = 
	{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};														

	const uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[queueFamily];

	cmdBuffer.gfxApiObjectPtr = &singleUseCmdBuffer[familyIndex];

	VK_ASSERT_SUCCESS(vkResetFences(m_VulkanContext.device, 1, &singleUseCmdBufferFence));
	VK_ASSERT_SUCCESS(vkBeginCommandBuffer(singleUseCmdBuffer[familyIndex], &beginInfo));
}

void VulkanRenderBackend::submitSingleUseCommandBuffer(CommandBuffer cmdBuffer, QueueFamily queueFamily)
{
	uint32_t familyIndex = m_VulkanContext.queueFamilyIndices[queueFamily];

	VkCommandBuffer vkCmdBuffer = *static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);

	VK_ASSERT_SUCCESS(vkEndCommandBuffer(vkCmdBuffer));

	VkSubmitInfo submitInfo =
	{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.waitSemaphoreCount = 0,
		.pWaitSemaphores = VK_NULL_HANDLE,
		.commandBufferCount = 1,
		.pCommandBuffers = &vkCmdBuffer,
		.signalSemaphoreCount = 0,
		.pSignalSemaphores = VK_NULL_HANDLE,
	};
	
	VK_ASSERT_SUCCESS(vkQueueSubmit(m_VulkanContext.queue[queueFamily], 1, &submitInfo, singleUseCmdBufferFence));
	VK_ASSERT_SUCCESS(vkWaitForFences(m_VulkanContext.device, 1, &singleUseCmdBufferFence, VK_TRUE, UINT64_MAX));
	VkCommandBufferResetFlags resetCmdBufferFlags = 0;
	VK_ASSERT_SUCCESS(vkResetCommandBuffer(vkCmdBuffer, resetCmdBufferFlags));
}

void* VulkanRenderBackend::mapBuffer(Buffer& buffer, size_t offsetBytes, size_t sizeBytes)
{
	if (buffer.isMapped)
	{
		return buffer.mapPtr;
	}

	VulkanBuffer const * pVulkanBuffer = m_bufferManager.getPtrToConstResource(buffer.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanBuffer);
	vkMapMemory(m_VulkanContext.device, pVulkanBuffer->memory, offsetBytes, sizeBytes, 0, &buffer.mapPtr);
	buffer.isMapped = true;
	return buffer.mapPtr;
}

void VulkanRenderBackend::unmapBuffer(Buffer& buffer)
{
	VulkanBuffer const* pVulkanBuffer = m_bufferManager.getPtrToConstResource(buffer.gfxApiResourceHandle);
	ENGINE_ASSERT(pVulkanBuffer);
	vkUnmapMemory(m_VulkanContext.device, pVulkanBuffer->memory);
	buffer.isMapped = false;
}

bool VulkanRenderBackend::createVulkanFrames()
{
	for (uint32_t i = 0; i < NUM_FRAMES_IN_FLIGHT; i++)
	{
		Frame& frame = m_frames[i];

		for (int queueIndex = 0; queueIndex < QueueFamily::QF_COUNT; queueIndex++)
		{
			if (frame.cmdBuffer[queueIndex] == VK_NULL_HANDLE)
			{
				// One command pool per queue family, per frame
				VkCommandPoolCreateInfo poolCreateInfo = {};
				poolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
				poolCreateInfo.queueFamilyIndex = queueIndex;
				poolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
				VkResult result = vkCreateCommandPool(m_VulkanContext.device, &poolCreateInfo, nullptr, &frame.cmdPool[queueIndex]);
				ENGINE_ASSERT(VK_SUCCESS == result);
				pushToDeletionQueue([=]() { vkDestroyCommandPool(m_VulkanContext.device, frame.cmdPool[queueIndex], nullptr); });

				// One command buffer per queue family, per frame
				VkCommandBufferAllocateInfo allocInfo = {};
				allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
				allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
				allocInfo.commandBufferCount = 1;
				allocInfo.commandPool = frame.cmdPool[queueIndex];
				result = vkAllocateCommandBuffers(m_VulkanContext.device, &allocInfo, &frame.cmdBuffer[queueIndex]);
				ENGINE_ASSERT(VK_SUCCESS == result);
			}

			if (frame.cmdBufferCompletedExecutionFence[queueIndex] == VK_NULL_HANDLE)
			{
				VkFenceCreateInfo fenceInfo = {};
				fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
				fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
				VkResult result = VK_ERROR_UNKNOWN;
				VK_ASSERT_SUCCESS(result = vkCreateFence(m_VulkanContext.device, &fenceInfo, nullptr, &frame.cmdBufferCompletedExecutionFence[queueIndex]));
				pushToDeletionQueue([=]() { vkDestroyFence(m_VulkanContext.device, frame.cmdBufferCompletedExecutionFence[queueIndex], nullptr); });
			}

			if (frame.queueSubmitSemaphore == VK_NULL_HANDLE)
			{
				VkSemaphoreCreateInfo semaphoreInfo = {};
				semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
				VkResult result = VK_ERROR_UNKNOWN;
				VK_ASSERT_SUCCESS(result = vkCreateSemaphore(m_VulkanContext.device, &semaphoreInfo, nullptr, &frame.queueSubmitSemaphore));
				pushToDeletionQueue([=]() { vkDestroySemaphore(m_VulkanContext.device, frame.queueSubmitSemaphore, nullptr); });
			}
		}
	}

	return true;
}

VulkanRenderBackend::~VulkanRenderBackend()
{

}

#endif ENGINE_PLATFORM_VULKAN // ENGINE_PLATFORM_VULKAN
