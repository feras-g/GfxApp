#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class ForwardRenderer : public BaseRenderer
{
public:
	ForwardRenderer() = default;

	void init(RenderBackend& renderBackend, CommonRenderResources& rendererCommon, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges);

	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;

	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;
	virtual void displayUI() final override;
	virtual void destroy() final override;

	Texture const& getColorAttachmentTexture();
	Texture const& getDepthAttachmentTexture();
	RenderPassAttachment const& getColorAttachment();
	RenderPassAttachment const& getDepthAttachment();

	GraphicsPipeline const& getStaticMeshGraphicsPipeline() const { return m_StaticMeshGraphicsPipeline; }
	GraphicsPipeline const& getSkinnedMeshGraphicsPipeline() const { return m_SkinnedMeshGraphicsPipeline; }

	
	void bindStaticMeshPipeline(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const { renderBackend.bindPipeline(cmdBuffer, m_StaticMeshGraphicsPipeline); renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL); }
	void bindSkinnedMeshPipeline(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const { renderBackend.bindPipeline(cmdBuffer, m_SkinnedMeshGraphicsPipeline); renderBackend.setPolygonMode(cmdBuffer, PolygonMode::FILL); }

protected:
	/* 
		Creates the textures and attachments (render targets) for the render passes
	*/
	virtual void createAttachments(RenderBackend& renderBackend) final override {};
	virtual void createRenderPass(RenderBackend& renderBackend) final override;

	virtual void createShaders(RenderBackend& renderBackend) final override;
	virtual void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges) final override;

	const uint32_t m_ColorAttachmentIndex = 0;
	const uint32_t m_DepthAttachmentIndex = 1;

	Shader m_StaticMeshVertexShader;
	GraphicsPipeline m_StaticMeshGraphicsPipeline;

	Shader m_SkinnedMeshVertexShader;
	GraphicsPipeline m_SkinnedMeshGraphicsPipeline;

	/*
		0 : Color
		1 : Depth
	*/
	std::array<RenderPassAttachment*, 2> m_Attachments;
	uint32_t m_RenderWidth;
	uint32_t m_RenderHeight;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;
};