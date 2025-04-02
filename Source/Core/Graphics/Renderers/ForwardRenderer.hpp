#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class ForwardRenderer : public BaseRenderer
{
public:
	ForwardRenderer() = default;

	void init(RenderBackend& renderBackend, CommonRenderResources& rendererCommon, DescriptorSetLayout staticMeshLayout, DescriptorSetLayout skinnedMeshLayout, const std::vector<PushConstantRange>& pushConstantRanges);

	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;

	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) final override;
	virtual void displayUI() final override;
	virtual void destroy() final override;

	Texture const& getColorAttachmentTexture(uint32_t frameIndex);
	Texture const& getDepthAttachmentTexture(uint32_t frameIndex);
	RenderPassAttachment const& getColorAttachment(uint32_t frameIndex);
	RenderPassAttachment const& getDepthAttachment(uint32_t frameIndex);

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
	void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, CommonRenderResources& rendererCommon, DescriptorSetLayout staticMeshLayout, DescriptorSetLayout skinnedMeshLayout, const std::vector<PushConstantRange>& pushConstantRanges);

	Shader m_StaticMeshVertexShader;
	GraphicsPipeline m_StaticMeshGraphicsPipeline;

	Shader m_SkinnedMeshVertexShader;
	GraphicsPipeline m_SkinnedMeshGraphicsPipeline;

	std::array<RenderPassAttachment*, RenderBackend::NUM_FRAMES_IN_FLIGHT> m_ColorAttachments;
	std::array<RenderPassAttachment*, RenderBackend::NUM_FRAMES_IN_FLIGHT> m_DepthAttachments;

	uint32_t m_RenderWidth;
	uint32_t m_RenderHeight;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;
};