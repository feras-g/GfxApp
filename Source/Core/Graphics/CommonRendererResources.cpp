#include "CommonRendererResources.hpp"

void CommonRenderResources::create(RenderBackend& renderBackend, Config& config)
{
	pRenderBackend = &renderBackend;
	pActiveCamera = config.pActiveCamera;

	/* Per-frame data */
	for (size_t frameIdx = 0; frameIdx < perFrameData.size(); frameIdx++)
	{
		/* Color attachment */
		offscreenColorAttachment[frameIdx] = RenderPassColorAttachment();
		offscreenColorAttachment[frameIdx].texture.debugName = "CommonRenderResources Color Attachment";
		offscreenColorAttachment[frameIdx].texture.desc =
		{
			.width = config.renderWidth,
			.height = config.renderHeight,
			.format = config.colorAttachmentFormat,
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_COLOR,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_COLOR_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
		};
		renderBackend.createTexture(offscreenColorAttachment[frameIdx].texture, nullptr, 0, false);

		/* Depth attachment */
		offscreenDepthAttachment[frameIdx] = RenderPassDepthAttachment();
		offscreenDepthAttachment[frameIdx].texture.debugName = "CommonRenderResources Depth Attachment";
		offscreenDepthAttachment[frameIdx].texture.desc =
		{
			.width = config.renderWidth,
			.height = config.renderHeight,
			.format = config.depthAttachmentFormat,
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_DEPTH,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
		};
		renderBackend.createTexture(offscreenDepthAttachment[frameIdx].texture, nullptr, 0, false);

		/* Per Frame Data */
		perFrameData[frameIdx].uniformBuffer.debugName = (std::string("Per frame data #") + std::to_string(frameIdx)).c_str();
		perFrameData[frameIdx].uniformBuffer.desc.usageFlags = BufferDesc::UNIFORM_BUFFER;
		perFrameData[frameIdx].uniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		perFrameData[frameIdx].uniformBuffer.desc.sizeBytes = sizeof(FrameData::CPU);
		renderBackend.createBuffer(perFrameData[frameIdx].uniformBuffer, &perFrameData[frameIdx].CPU, sizeof(FrameData::CPU));

		perFrameData[frameIdx].descriptorSet.debugName = (std::string("Per frame data #") + std::to_string(frameIdx)).c_str();
		perFrameData[frameIdx].descriptorSet.addBufferDescriptorBinding(DescriptorType::UNIFORM_BUFFER, ShaderStage::SHADER_STAGE_VERTEX, 1, { { perFrameData[frameIdx].uniformBuffer.gfxApiResourceHandle, 0, perFrameData[frameIdx].uniformBuffer.desc.sizeBytes } });
		
		renderBackend.createDescriptorSet(perFrameData[frameIdx].descriptorSet);
		renderBackend.updateDescriptorSet(perFrameData[frameIdx].descriptorSet);
	}

	perFrameDataDescriptorLayout = perFrameData[0].descriptorSet.getLayout();
}

void CommonRenderResources::initWithDefaultConfig(RenderBackend& renderBackend)
{
	CommonRenderResources::Config config;
	config.renderWidth = renderBackend.swapchain->desc.width;
	config.renderHeight = renderBackend.swapchain->desc.height;
	config.colorAttachmentFormat = renderBackend.swapchain->desc.format;
	config.depthAttachmentFormat = Format::D16_UNORM;
	create(renderBackend, config);
}

void CommonRenderResources::updateFrameData(bool canUpdate, float deltaTimeMs)
{
	if (canUpdate)
	{
		pActiveCamera->update(deltaTimeMs);

		uint32_t frameIndex = pRenderBackend->getCurrentFrameIndex();
		perFrameData[frameIndex].CPU.data.viewProjection = pActiveCamera->getProjection() * pActiveCamera->getView();
		perFrameData[frameIndex].CPU.data.viewInv = glm::inverse(pActiveCamera->getView());
		perFrameData[frameIndex].CPU.data.projectionInv = glm::inverse(pActiveCamera->getProjection());
		perFrameData[frameIndex].CPU.data.dt = Timer::getTime();
		memcpy(perFrameData[frameIndex].uniformBuffer.mapPtr, &perFrameData[frameIndex].CPU, sizeof(perFrameData[frameIndex].CPU));
	}
	


}

