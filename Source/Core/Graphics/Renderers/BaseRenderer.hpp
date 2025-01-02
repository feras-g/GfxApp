#pragma once

#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/Renderers/RendererCommon.hpp>

#include <Core/EngineImGui.h>

struct RendererDesc
{
	std::vector<DescriptorSetLayout> descriptorSetLayouts;
	std::vector<PushConstantRange> pushConstantRanges;
	RenderPassAttachment colorAttachment;
	RenderPassAttachment depthAttachment;
};

class BaseRenderer
{
public:
	/*
		@param descriptorSetLayouts[in] Information about how many descriptor sets, and their layout needed when creating the shaders
	*/
	virtual void init(RenderBackend& renderBackend, const RendererDesc& desc) {};
	virtual void init(RenderBackend& renderBackend, std::span<DescriptorSetLayout> descriptorSetLayouts, uint32_t renderWidth, uint32_t renderHeight) {};
	virtual void beginRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) {};
	virtual void endRenderPass(RenderBackend& renderBackend, CommandBuffer cmdBuffer) {};
	virtual void displayUI() {};
	virtual void destroy() {};
	virtual void bindPipeline(RenderBackend& renderBackend, CommandBuffer cmdBuffer) const;

	GraphicsPipeline const& getGraphicsPipeline() { return m_GraphicsPipeline; }
protected:
	const char* m_debugName;

	virtual void createAttachments(RenderBackend& renderBackend) {};
	virtual void createRenderPass(RenderBackend& renderBackend) {};
	virtual void createShaders(RenderBackend& renderBackend) {};
	virtual void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts) {};
	virtual void createGraphicsPipeline(RenderBackend& renderBackend, const RenderPassDesc& renderPassDesc, std::span<DescriptorSetLayout> descriptorSetLayouts, std::span<PushConstantRange> pushConstantRanges) {};

	bool m_bAttachmentsCreated = false;
	bool m_bRenderPassCreated = false;
	bool m_bInitSuccess = false;
	bool m_bRenderPassStarted = false;
	bool m_bShadersCreated = false;
	bool m_bGraphicsPipelineCreated = false;

	ViewportDesc m_ViewportDesc;
	Rect m_ScissorDesc;
	RenderPassDesc m_RenderPassDesc;
	GraphicsPipeline m_GraphicsPipeline;
	Shader m_VertexShader;
	Shader m_FragmentShader;
};