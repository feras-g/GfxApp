#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class FullscreenQuadRenderer : public BaseRenderer
{
public:
	virtual void init(RenderBackend& renderBackend, const RenderPassAttachment& colorAttachment, std::string_view fragmentShaderFilename, std::span<DescriptorSet> fragmentShaderDescriptorSets);
	virtual void render(RenderBackend& renderBackend, CommandBuffer& cmdBuffer);

	std::vector<DescriptorSet> descriptorSets;
protected:
	void createShaders(RenderBackend& renderBackend, std::string_view fragmentShaderFilename);
	virtual void createGraphicsPipeline(RenderBackend& renderBackend);

	RenderPassDesc m_RenderPassDesc;
	Shader m_VertexShader;
	Shader m_FragmentShader;

	std::array<RenderPassAttachment, 1> m_Attachments = { RenderPassColorAttachment() };

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;

	RenderPassAttachment m_ColorAttachment;
};