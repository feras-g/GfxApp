#include "CommonRendererResources.hpp"

#include <Core/Camera/Camera.h>
#include <Core/Graphics/RenderBackends/RenderBackend.h>

void CommonRendererResources::create(RenderBackend& renderBackend, Config& config)
{
	pRenderBackend = &renderBackend;
	pActiveCamera = config.pActiveCamera;

	/* Per-frame data */
	for (size_t frameIdx = 0; frameIdx < perFrameData.size(); frameIdx++)
	{
		/* Color attachment */
		offscreenColorAttachment[frameIdx] = RenderPassColorAttachment();
		offscreenColorAttachment[frameIdx].texture.debugName = "CommonRendererResources Color Attachment";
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
		renderBackend.CreateTexture(offscreenColorAttachment[frameIdx].texture, nullptr, 0, false);

		/* Depth attachment */
		offscreenDepthAttachment[frameIdx] = RenderPassDepthAttachment();
		offscreenDepthAttachment[frameIdx].texture.debugName = "CommonRendererResources Depth Attachment";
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
		renderBackend.CreateTexture(offscreenDepthAttachment[frameIdx].texture, nullptr, 0, false);

		/* Per Frame Data */
		perFrameData[frameIdx].uniformBuffer.debugName = (std::string("Per frame data #") + std::to_string(frameIdx)).c_str();
		perFrameData[frameIdx].uniformBuffer.desc.usageFlags = BufferUsage::BU_UNIFORM_BUFFER;
		perFrameData[frameIdx].uniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
		perFrameData[frameIdx].uniformBuffer.desc.sizeBytes = sizeof(FrameData::CPU);
		renderBackend.CreateBuffer(perFrameData[frameIdx].uniformBuffer, &perFrameData[frameIdx].CPU, sizeof(FrameData::CPU));

		perFrameData[frameIdx].descriptorSet.debugName = (std::string("Per frame data #") + std::to_string(frameIdx)).c_str();
		perFrameData[frameIdx].descriptorSet.AddBufferDescriptorBinding(DescriptorType::UNIFORM_BUFFER, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 1, { { perFrameData[frameIdx].uniformBuffer.GetGfxApiResourceHandle(), 0, perFrameData[frameIdx].uniformBuffer.desc.sizeBytes} });

		renderBackend.CreateDescriptorSet(perFrameData[frameIdx].descriptorSet);
		renderBackend.UpdateDescriptorSet(perFrameData[frameIdx].descriptorSet);
	}

	perFrameDataDescriptorLayout = perFrameData[0].descriptorSet.GetLayout();
}

void CommonRendererResources::initWithDefaultConfig(RenderBackend& renderBackend)
{
	CommonRendererResources::Config config;
	config.renderWidth = renderBackend.swapchain->desc.width;
	config.renderHeight = renderBackend.swapchain->desc.height;
	config.colorAttachmentFormat = renderBackend.swapchain->desc.format;
	config.depthAttachmentFormat = Format::D16_UNORM;
	create(renderBackend, config);
}

void CommonRendererResources::UpdateFrameData(float cpuDeltaTimeMs)
{
	pActiveCamera->Update();
	
	uint32_t frameIndex = pRenderBackend->GetCurrentFrameIndex();
	perFrameData[frameIndex].CPU.data.viewProjection = pActiveCamera->getProjection() * pActiveCamera->getView();
	perFrameData[frameIndex].CPU.data.viewInv = glm::inverse(pActiveCamera->getView());
	perFrameData[frameIndex].CPU.data.projectionInv = glm::inverse(pActiveCamera->getProjection());
	perFrameData[frameIndex].CPU.data.timeSeconds = static_cast<float>(Timer::GetTime());
	perFrameData[frameIndex].CPU.data.cameraPosWS = pActiveCamera->GetCurrentCameraController().GetPosition();
	memcpy(perFrameData[frameIndex].uniformBuffer.mapPtr, &perFrameData[frameIndex].CPU, sizeof(perFrameData[frameIndex].CPU));
}

