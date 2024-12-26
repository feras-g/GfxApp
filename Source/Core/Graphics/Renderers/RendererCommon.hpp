#pragma once

/* Resources common to all renderers */

struct RendererCommon
{
	RenderPassAttachment offscreenColorAttachment;
	RenderPassAttachment offscreenDepthAttachment;

	void create(RenderBackend& renderBackend, uint32_t width, uint32_t height, Format colorFormat, Format depthFormat)
	{
		/* Color attachment */
		offscreenColorAttachment = RenderPassColorAttachment();
		offscreenColorAttachment.texture.desc =
		{
			.width = width,
			.height = height,
			.format = colorFormat,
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
			.width = width,
			.height = height,
			.format = depthFormat,
			.imageLayout = ImageLayout::UNDEFINED,
			.imageAspect = ImageAspect::ASPECT_DEPTH,
			.imageType = ImageType::TEXTURE_2D,
			.imageUsage = static_cast<ImageUsage>(ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT | ImageUsage::USAGE_SAMPLED)
		};
		renderBackend.createTexture(offscreenDepthAttachment.texture, nullptr, 0, false);
	}

	void resize(RenderBackend& renderBackend, uint32_t width, uint32_t height)
	{
		/* Destroy previous versions and create new resized textures */
	}
};