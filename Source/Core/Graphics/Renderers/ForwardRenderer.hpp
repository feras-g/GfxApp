#pragma once

#include <Core/Graphics/Renderers/RendererBase.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>

struct CommonRendererResources;
class RenderBackend;
struct PushConstantRange;

class ForwardRenderer
{
public:
	ForwardRenderer() = default;

	void Init(RenderBackend& renderBackend, CommonRendererResources& rendererCommon, const std::vector<PushConstantRange>& pushConstantRanges);

	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	virtual void displayUI();
	virtual void destroy();

	Texture const& getColorAttachmentTexture(uint32_t frameIndex);
	Texture const& getDepthAttachmentTexture(uint32_t frameIndex);
	RenderPassAttachment const& getColorAttachment(uint32_t frameIndex);
	RenderPassAttachment const& getDepthAttachment(uint32_t frameIndex);

	GraphicsPipeline const& getStaticMeshGraphicsPipeline() const { return m_StaticMeshGraphicsPipeline; }
	GraphicsPipeline const& getSkinnedMeshGraphicsPipeline() const { return m_SkinnedMeshGraphicsPipeline; }

protected:
	/* 
		Creates the textures and attachments (render targets) for the render passes
	*/
	void CreateRenderPass();

	void CreateShaders(RenderBackend& renderBackend);
	void CreateGraphicsPipeline(RenderBackend& renderBackend, CommonRendererResources& rendererCommon, const std::vector<PushConstantRange>& pushConstantRanges);

	Shader m_StaticMeshVertexShader;
	GraphicsPipeline m_StaticMeshGraphicsPipeline;

	Shader m_SkinnedMeshVertexShader;
	GraphicsPipeline m_SkinnedMeshGraphicsPipeline;

	std::array<RenderPassAttachment*, NUM_FRAMES_IN_FLIGHT> m_ColorAttachments;
	std::array<RenderPassAttachment*, NUM_FRAMES_IN_FLIGHT> m_DepthAttachments;

	uint32_t m_RenderWidth;
	uint32_t m_RenderHeight;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;

	RendererDesc m_RendererDesc;
};