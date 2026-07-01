#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_RENDERERBASE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_RENDERERBASE_HPP

#include "Graphics/RenderPass.hpp"
#include "Graphics/Shader.hpp"
#include "Graphics/PushConstantRange.hpp"
#include "Graphics/DescriptorSet.hpp"
#include "Graphics/Pipeline.hpp"
#include "Graphics/CommandBuffer.hpp"
#include "Misc/GeometryTypes.hpp"

#include <vector>

class RenderBackend;

struct RendererAttachments
{
	RenderPassAttachment colorAttachment;
	RenderPassAttachment depthAttachment;
};

struct RendererResources
{
	std::vector<DescriptorSet> descriptorSets;
	std::vector<PushConstantRange> pushConstantRanges;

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

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERER_RENDERERBASE_HPP
