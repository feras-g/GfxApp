#include "Core/Include/Graphics/RenderGraph/RenderGraph.hpp"

void RenderGraph::AddResource(const std::string& name, Format format, Extent2D extent, ImageUsage usage, ImageLayout initialLayout, ImageLayout finalLayout)
{
	
}

void RenderGraph::AddPass(const std::string & name, const std::vector<std::string>&inputs, const std::vector<std::string>&outputs, std::function<void(CommandBuffer)> execute)
{

}
