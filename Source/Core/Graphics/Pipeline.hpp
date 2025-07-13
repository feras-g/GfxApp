#pragma once

#include <vector>

#include <Core/Graphics/GraphicsApiResource.hpp>
#include <Core/Graphics/ResourceManager/ResourceHandle.hpp>
#include <Core/Graphics/GraphicsPipelineStates.hpp>
#include <Core/Graphics/DescriptorSet.hpp>
#include <Core/Graphics/PushConstantRange.hpp>
#include <Core/Graphics/RenderPass.hpp>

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

struct GraphicsPipeline : GraphicsApiResource
{
	GraphicsPipelineDesc desc;
};

struct ComputePipelineDesc
{
	ResourceHandle CS;
	std::vector<DescriptorSetLayout> descriptorSetLayouts;
	std::vector<PushConstantRange> pushConstantRanges;
};

struct ComputePipeline : GraphicsApiResource
{
	ComputePipelineDesc desc;
};