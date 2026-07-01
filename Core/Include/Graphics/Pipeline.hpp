#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_PIPELINE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_PIPELINE_HPP

#include <vector>

#include <Graphics/GraphicsResource.hpp>
#include <Graphics/ResourceManager/ResourceHandle.hpp>
#include <Graphics/GraphicsPipelineStates.hpp>
#include <Graphics/DescriptorSet.hpp>
#include <Graphics/PushConstantRange.hpp>
#include <Graphics/RenderPass.hpp>

struct GraphicsPipelineDesc
{
	ResourceHandle VS;
	ResourceHandle FS;

	VertexInputStateDesc vertexInputState;
	PrimitiveTopology primitiveTopology = PrimitiveTopology::TRIANGLE_LIST;	// D3D12 doesn't have Input Assembly State
	RasterizationStateDesc rasterizationState;
	MultisampleStateDesc multisampleState;
	DepthStencilStateDesc depthStencilState;
	ColorBlendStateDesc colorBlendState;

	std::vector<DescriptorSetLayout> descriptorSetLayouts;
	std::vector<PushConstantRange> pushConstantRanges;

	RenderPassDesc renderPassDesc;
};

struct GraphicsPipeline : GraphicsResource
{
	GraphicsPipelineDesc desc;
};

struct ComputePipelineDesc
{
	ResourceHandle CS;
	std::vector<DescriptorSetLayout> descriptorSetLayouts;
	std::vector<PushConstantRange> pushConstantRanges;
};

struct ComputePipeline : GraphicsResource
{
	ComputePipelineDesc desc;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_PIPELINE_HPP
