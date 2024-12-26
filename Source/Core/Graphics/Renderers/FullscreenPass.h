#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class FullscreenQuadRenderer : public BaseRenderer
{
public:
	virtual void init(RenderBackend& renderBackend);
	virtual void render(RenderBackend& renderBackend, CommandBuffer& cmdBuffer);

	Shader fragmentShader;
	std::vector<DescriptorSet> descriptorSets;
protected:
	void createShaders(RenderBackend& renderBackend);
	virtual void createGraphicsPipeline(RenderBackend& renderBackend);

	RenderPassDesc m_RenderPassDesc;
	Shader m_VertexShader;

	std::array<RenderPassAttachment, 1> m_Attachments = { RenderPassColorAttachment() };

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;
};