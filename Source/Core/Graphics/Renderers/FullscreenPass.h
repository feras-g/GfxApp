#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class FullscreenPass : public BaseRenderer
{
public:
	virtual void init(RenderBackend& renderBackend, Shader& fragmentShader, std::span<DescriptorSetLayout> descriptorSetLayouts, uint32_t renderWidth, uint32_t renderHeight);
	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;
	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;
	virtual void displayUI() final override;
	virtual void destroy() final override;
	virtual void bindPipeline(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const;
protected:
	virtual void createAttachments(RenderBackend& renderBackend) final override;
	virtual void createRenderPass(RenderBackend& renderBackend) final override;
	void createShaders(RenderBackend& renderBackend);
	virtual void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts) final override;

	RenderPassDesc m_RenderPassDesc;
	GraphicsPipeline m_GraphicsPipeline;
	Shader m_VertexShader;
	Shader m_FragmentShader;

	/*
		0 : Color
	*/
	std::array<RenderPassAttachment, 1> m_Attachments;

	uint32_t m_ColorAttachmentIndex = 0;
	Texture m_OffscreenColorBuffer;
	uint32_t m_OffscreenBufferWidth;
	uint32_t m_OffscreenBufferHeight;
	const Format m_ColorFormat = Format::R8G8B8A8_UNORM;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;
};