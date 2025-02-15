#pragma once

#include <Core/Graphics/Renderers/BaseRenderer.hpp>

class FullscreenQuadRenderer
{
public:
	virtual void init(RenderBackend& renderBackend, const RenderPassAttachment& colorAttachment, std::string_view fragmentShaderFilename, std::span<DescriptorSet> fragmentShaderDescriptorSets);
	virtual void render(RenderBackend& renderBackend, CommandBuffer& cmdBuffer);

	std::vector<DescriptorSet> descriptorSets;
	GraphicsPipeline graphicsPipeline;
	RenderPassDesc renderPassDesc;
	RenderPassAttachment colorAttachment;

protected:
	void createShaders(RenderBackend& renderBackend, std::string_view fragmentShaderFilename);
	virtual void createGraphicsPipeline(RenderBackend& renderBackend);

	Shader m_VertexShader;
	Shader m_FragmentShader;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;

};