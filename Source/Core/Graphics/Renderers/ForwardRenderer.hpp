#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class ForwardRenderer : public BaseRenderer
{
public:
	ForwardRenderer() = default;
	virtual void init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, uint32_t renderWidth, uint32_t renderHeight) final override;
	
	/* Render to the provided attachments instead of creating them */
	void init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, RenderPassAttachment colorAttachment, RenderPassAttachment depthAttachment);

	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;
	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;
	virtual void displayUI() final override;
	virtual void destroy() final override;

	Texture const& getColorAttachmentTexture();
	Texture const& getDepthAttachmentTexture();
	RenderPassAttachment const& getColorAttachment();
	RenderPassAttachment const& getDepthAttachment();

protected:
	/* 
		Creates the textures and attachments (render targets) for the render passes
	*/
	virtual void createAttachments(RenderBackend& renderBackend) final override;
	virtual void createRenderPass(RenderBackend& renderBackend) final override;

	virtual void createShaders(RenderBackend& renderBackend) final override;
	virtual void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts) final override;

	const uint32_t m_ColorAttachmentIndex = 0;
	const uint32_t m_DepthAttachmentIndex = 1;

	/*
		0 : Color
		1 : Depth
	*/
	std::array<RenderPassAttachment, 2> m_Attachments;

	Texture m_OffscreenColorBuffer;
	Texture m_OffscreenDepthBuffer;

	uint32_t m_OffscreenBufferWidth;
	uint32_t m_OffscreenBufferHeight;
	Format m_ColorFormat = Format::R8G8B8A8_UNORM;
	Format m_DepthFormat = Format::D16_UNORM;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;
};