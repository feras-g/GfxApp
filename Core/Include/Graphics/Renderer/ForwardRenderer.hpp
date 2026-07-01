#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_FORWARDRENDERER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_FORWARDRENDERER_HPP

#include "Graphics/Renderer/RendererBase.hpp"
#include "Graphics/RenderBackend/RenderBackend.hpp"

struct Frame;
class RenderBackend;
struct PushConstantRange;

class ForwardRenderer : public RendererBase
{
public:
	ForwardRenderer() = default;
	virtual void Init(RenderBackend& renderBackend, const RendererAttachments& rendererAttachments) final override;

	void Init(RenderBackend& renderBackend, std::span<Frame> frames, const std::vector<PushConstantRange>& pushConstantRanges);

	virtual void BeginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	virtual void EndRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer);
	virtual void displayUI();
	virtual void Destroy();

	Texture const& getColorAttachmentTexture(uint32_t frameIndex);
	Texture const& getDepthAttachmentTexture(uint32_t frameIndex);
	RenderPassAttachment const& getColorAttachment(uint32_t frameIndex);
	RenderPassAttachment const& getDepthAttachment(uint32_t frameIndex);

protected:
	/* 
		Creates the textures and attachments (render targets) for the render passes
	*/
	void CreateRenderPass();

	void CreateShaders(RenderBackend& renderBackend);
	void CreateGraphicsPipeline(RenderBackend& renderBackend, std::span<Frame> frames, const std::vector<PushConstantRange>& pushConstantRanges);
	virtual void CreatePipelines(RenderBackend& renderBackend) final override;

	std::array<RenderPassAttachment*, NUM_FRAMES_IN_FLIGHT> m_ColorAttachments;
	std::array<RenderPassAttachment*, NUM_FRAMES_IN_FLIGHT> m_DepthAttachments;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;

	RendererResources m_RendererResources;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_FORWARDRENDERER_HPP
