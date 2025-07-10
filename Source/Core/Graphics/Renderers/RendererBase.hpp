#pragma once

#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/CommonRendererResources.hpp>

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