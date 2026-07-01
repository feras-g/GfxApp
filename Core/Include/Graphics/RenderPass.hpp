#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERPASS_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERPASS_HPP

#include <Graphics/GraphicsEnums.hpp>
#include <Graphics/Texture.hpp>

struct RenderPassAttachment
{
	Texture texture;

	constexpr Format getFormat() const { return texture.desc.format; }

	AttachmentType type = AttachmentType::COLOR_ATTACHMENT;
	AttachmentLoadOp loadOp = AttachmentLoadOp::CLEAR;
	AttachmentStoreOp storeOp = AttachmentStoreOp::STORE;
	ImageLayout layoutBeforeRenderPass = ImageLayout::UNDEFINED;
	ImageLayout layoutAfterRenderPass = ImageLayout::UNDEFINED;

	float clearValue[4]{ 1.0f, 1.0f, 1.0f, 1.0f };
	float depthClearValue = 1.0f;
	uint32_t stencilClearValue = 1;
};

struct RenderPassColorAttachment : RenderPassAttachment
{
	RenderPassColorAttachment()
	{
		type = AttachmentType::COLOR_ATTACHMENT;
		loadOp = AttachmentLoadOp::CLEAR;
		storeOp = AttachmentStoreOp::STORE;
		layoutBeforeRenderPass = ImageLayout::COLOR_ATTACHMENT;
		layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
		clearValue[0] = 1.0f;
		clearValue[1] = 1.0f;
		clearValue[2] = 1.0f;
		clearValue[3] = 1.0f;
	}
};

struct RenderPassDepthStencilAttachment : RenderPassAttachment
{
	RenderPassDepthStencilAttachment()
	{
		type = AttachmentType::DEPTH_STENCIL_ATTACHMENT;
		loadOp = AttachmentLoadOp::CLEAR;
		storeOp = AttachmentStoreOp::STORE;
		layoutBeforeRenderPass = ImageLayout::DEPTH_STENCIL_ATTACHMENT;
		layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
		depthClearValue = 1.0f;
		stencilClearValue = 1;
	}
};

struct RenderPassDepthAttachment : RenderPassAttachment
{
	RenderPassDepthAttachment()
	{
		type = AttachmentType::DEPTH_ATTACHMENT;
		loadOp = AttachmentLoadOp::CLEAR;
		storeOp = AttachmentStoreOp::STORE;
		layoutBeforeRenderPass = ImageLayout::DEPTH_ATTACHMENT;
		layoutAfterRenderPass = ImageLayout::SHADER_READ_ONLY;
		depthClearValue = 1.0f;
	}
};

struct RenderPassDesc
{
	std::vector<Format> colorFormats;
	Format depthStencilFormat = Format::NONE;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERPASS_HPP
