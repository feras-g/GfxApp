#include "Graphics/Frame.hpp"

#include "Camera/Camera.hpp"
#include "Graphics/RenderBackend/RenderBackend.hpp"

void Frame::CreateResources(RenderBackend& renderBackend, FrameConfig& config)
{
	/* Create frame attachments */

	/* Color */
	attachments.color = RenderPassColorAttachment();
	attachments.color.texture.debugName = "Frame Color Attachment";
	attachments.color.texture.desc =
	{
		.width = config.renderWidth,
		.height = config.renderHeight,
		.format = config.colorAttachmentFormat,
		.imageLayout = ImageLayout::UNDEFINED,
		.imageAspect = ImageAspect::ASPECT_COLOR,
		.imageType = ImageType::TEXTURE_2D,
		.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_COLOR_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
	};
	renderBackend.CreateTexture(attachments.color.texture, nullptr, 0, false);

	/* Depth */
	attachments.depth = RenderPassDepthAttachment();
	attachments.depth.texture.debugName = "Frame Depth Attachment";
	attachments.depth.texture.desc =
	{
		.width = config.renderWidth,
		.height = config.renderHeight,
		.format = config.depthAttachmentFormat,
		.imageLayout = ImageLayout::UNDEFINED,
		.imageAspect = ImageAspect::ASPECT_DEPTH,
		.imageType = ImageType::TEXTURE_2D,
		.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
	};
	renderBackend.CreateTexture(attachments.depth.texture, nullptr, 0, false);

	/* Create frame data GPU buffers */
	dataUniformBuffer.debugName = "Frame data Uniform Buffer";
	dataUniformBuffer.desc.usageFlags = BufferUsage::BU_UNIFORM_BUFFER;
	dataUniformBuffer.desc.memoryTypeFlags = MemoryType::MEMORY_TYPE_HOST_VISIBLE;
	dataUniformBuffer.desc.sizeBytes = sizeof(FrameData);
	renderBackend.CreateBuffer(dataUniformBuffer, &data, sizeof(FrameData));

	dataDescriptorSet.debugName = "Frame data Descriptor Set";
	dataDescriptorSet.AddBufferDescriptorBinding(DescriptorType::UNIFORM_BUFFER, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT), 1, { { dataUniformBuffer.GetGfxApiResourceHandle(), 0, dataUniformBuffer.desc.sizeBytes} });

	renderBackend.CreateDescriptorSet(dataDescriptorSet);
	renderBackend.UpdateDescriptorSet(dataDescriptorSet);
}

void Frame::Init(RenderBackend& renderBackend)
{
	config.renderWidth = renderBackend.swapchain->desc.width;
	config.renderHeight = renderBackend.swapchain->desc.height;
	config.colorAttachmentFormat = renderBackend.swapchain->desc.format;
	config.depthAttachmentFormat = Format::D16_UNORM;
	CreateResources(renderBackend, config);
}

void Frame::UpdateData(const Camera& camera, float cpuDeltaTimeMs)
{
	const glm::mat4& view = camera.getView();
	const glm::mat4& proj = camera.getProjection();

	data.viewProjection = proj * view;
	data.viewInv = glm::inverse(view);
	data.projectionInv = glm::inverse(proj);
	data.timeSeconds = static_cast<float>(Timer::GetTime());
	data.cameraPosWS = camera.GetCurrentCameraController().GetPosition();
	memcpy(dataUniformBuffer.mapPtr, &data, sizeof(FrameData));
}

DescriptorSetLayout const & Frame::GetOrCreateFrameDataDescriptorSetLayout(RenderBackend& renderBackend)
{
	DescriptorBinding binding = { "Frame Data Uniform Buffer Binding", 0, 1,  DescriptorType::UNIFORM_BUFFER, (ShaderStage)((int)ShaderStage::SHADER_STAGE_VERTEX | (int)ShaderStage::SHADER_STAGE_FRAGMENT) };

	static DescriptorSetLayout frameDataDescriptorLayout;

	if (not frameDataDescriptorLayout.IsValid())
	{
		frameDataDescriptorLayout.debugName = "Frame Data Descriptor Set Layout";
		frameDataDescriptorLayout.bindings = { binding };
		renderBackend.CreateDescriptorSetLayout(frameDataDescriptorLayout);
	}

	return frameDataDescriptorLayout;
}
