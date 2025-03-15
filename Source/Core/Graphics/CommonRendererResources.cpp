#include "CommonRendererResources.hpp"

void CommonRenderResources::create(RenderBackend& renderBackend, Config& config)
{
	pRenderBackend = &renderBackend;
	pActiveCamera = config.pActiveCamera;

	/* Color attachment */
	offscreenColorAttachment = RenderPassColorAttachment();
	offscreenColorAttachment.texture.desc =
	{
		.width = config.width,
		.height = config.height,
		.format = config.offscreenColorAttachmentFormat,
		.imageLayout = ImageLayout::UNDEFINED,
		.imageAspect = ImageAspect::ASPECT_COLOR,
		.imageType = ImageType::TEXTURE_2D,
		.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_COLOR_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
	};
	renderBackend.createTexture(offscreenColorAttachment.texture, nullptr, 0, false);

	/* Depth attachment */
	offscreenDepthAttachment = RenderPassDepthAttachment();
	offscreenDepthAttachment.texture.desc =
	{
		.width = config.width,
		.height = config.height,
		.format = config.offscreenDepthAttachmentFormat,
		.imageLayout = ImageLayout::UNDEFINED,
		.imageAspect = ImageAspect::ASPECT_DEPTH,
		.imageType = ImageType::TEXTURE_2D,
		.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
	};
	renderBackend.createTexture(offscreenDepthAttachment.texture, nullptr, 0, false);

	/* Per-frame data */
	for (size_t frameIdx = 0; frameIdx < perFrameData.size(); frameIdx++)
	{
		perFrameData[frameIdx].GPUData.uniformBuffer.desc.usageFlags = BufferDesc::UNIFORM_BUFFER;
		perFrameData[frameIdx].GPUData.uniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		perFrameData[frameIdx].GPUData.uniformBuffer.desc.sizeBytes = sizeof(FrameData::CPUData);
		renderBackend.createBuffer(perFrameData[frameIdx].GPUData.uniformBuffer, &perFrameData[frameIdx].CPUData, sizeof(FrameData::CPUData));

		perFrameData[frameIdx].descriptorSet.addBufferDescriptorBinding(DescriptorType::UNIFORM_BUFFER, ShaderStage::SHADER_STAGE_VERTEX, 1, { { perFrameData[frameIdx].GPUData.uniformBuffer.gfxApiResourceHandle, 0, perFrameData[frameIdx].GPUData.uniformBuffer.desc.sizeBytes } });
		
		renderBackend.createDescriptorSet(perFrameData[frameIdx].descriptorSet);
		renderBackend.updateDescriptorSet(perFrameData[frameIdx].descriptorSet);
	}

	perFrameDataDescriptorLayout = perFrameData[0].descriptorSet.layout;

}

void CommonRenderResources::updateFrameData()
{
	uint32_t frameIndex = pRenderBackend->getCurrentFrameIndex();
	perFrameData[frameIndex].CPUData.viewProjection = pActiveCamera->getProjection() * pActiveCamera->getView();
	perFrameData[frameIndex].CPUData.viewInv = glm::inverse(pActiveCamera->getView());
	perFrameData[frameIndex].CPUData.projectionInv = glm::inverse(pActiveCamera->getProjection());
	perFrameData[frameIndex].CPUData.dt = Timer::getTime();
	memcpy(perFrameData[frameIndex].GPUData.uniformBuffer.mapPtr, &perFrameData[frameIndex].CPUData, sizeof(perFrameData[frameIndex].CPUData));
}

