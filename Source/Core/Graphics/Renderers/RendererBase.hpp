#pragma once

#include <vector>

#include <Core/Graphics/RenderPass.hpp>
#include <Core/Graphics/Shader.hpp>
#include <Core/Graphics/PushConstantRange.hpp>
#include <Core/Graphics/DescriptorSet.hpp>
#include <Core/Graphics/Pipeline.hpp>
#include <Core/Graphics/CommandBuffer.hpp>
#include <Core/GeometryTypes.h>

class RenderBackend;

struct RendererAttachments
{
	RenderPassAttachment colorAttachment;
	RenderPassAttachment depthAttachment;
};

struct RendererDesc
{
	std::vector<DescriptorSet> descriptorSets;
	std::vector<PushConstantRange> pushConstantRanges;
	RenderPassAttachment colorAttachment;
	RenderPassAttachment depthAttachment;

	VertexShader vertexShader;
	FragmentShader fragmentShader;
	ComputeShader computeShader;

	ViewportDesc viewportDesc;
	Rect scissorDesc;
	RenderPassDesc renderPassDesc;
	GraphicsPipeline graphicsPipeline;
};

class RendererBase
{
public:
	virtual void Init(RenderBackend& renderBackend, const RendererAttachments& rendererAttachments) = 0;
	virtual void Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet);

	GraphicsPipeline const& GetStaticMeshGraphicsPipeline() const { return m_StaticMeshGraphicsPipeline; }
	GraphicsPipeline const& GetSkinnedMeshGraphicsPipeline() const { return m_SkinnedMeshGraphicsPipeline; }

protected:
	virtual void CreateShaders(RenderBackend& renderBackend);
	virtual void CreatePipelines(RenderBackend& renderBackend) = 0;

	static inline Shader m_StaticMeshVertexShader;
	GraphicsPipeline m_StaticMeshGraphicsPipeline;

	static inline Shader m_SkinnedMeshVertexShader;
	GraphicsPipeline m_SkinnedMeshGraphicsPipeline;
};