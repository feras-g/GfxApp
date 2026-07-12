#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERGRAPH_RENDERGRAPH_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERGRAPH_RENDERGRAPH_HPP

#include <string>

#include "Core/Include/Graphics/Extent.hpp"
#include "Core/Include/Graphics/Texture.hpp"
#include "Core/Include/Graphics/CommandBuffer.hpp"
#include "Core/Include/Graphics/Semaphore.hpp"
#include "Core/Include/Graphics/RenderBackend/RenderBackendContext.hpp"

/*
* https://docs.vulkan.org/tutorial/latest/Building_a_Simple_Engine/Engine_Architecture/05_rendering_pipeline.html
* A rendergraph is a higher-level abstraction that represents the entire rendering process as a directed acyclic graph (DAG), where nodes are render passes and edges represent dependencies between them.
*/

// TODO : https://docs.vulkan.org/tutorial/latest/Building_a_Simple_Engine/Engine_Architecture/05_rendering_pipeline.html#_rendergraph_resource_registration_and_pass_definition_interface

class RenderGraph
{
public:
	explicit RenderGraph(RenderBackendContext& context) : renderBackendContext(context) {}

	void AddResource(const std::string& name, Format format, Extent2D extent, ImageUsage usage, ImageLayout initialLayout, ImageLayout finalLayout);
	void AddPass(const std::string& name, const std::vector<std::string>& inputs, const std::vector<std::string>& outputs, std::function<void(CommandBuffer)> execute);
private:
	// Represents an image resource used in the render graph
	struct Resource
	{
		std::string name;				// Human readable name of the resource, used for debugging and referencing in the graph
		Texture texture;				// To-be allocated texture resource, created by the render graph
		ImageLayout initialLayout;		// Expected layout of the resource when the render pass starts
		ImageLayout finalLayout;		// Required layout of the resource when the render pass finishes
	};

	// Represents a distinct rendering operation in the render graph with defined inputs and outputs
	struct Pass
	{
		std::string name;								// Name of the render pass, used for debugging
		std::vector<std::string> inputs;				// Resources that this pass reads from (dependencies)
		std::vector<std::string> outputs;				// Resources that this pass writes to (products)
		std::function<void(CommandBuffer)> execute;		// The rendering code for this pass
	};

	std::unordered_map<std::string, Resource> resources; // All resources referenced in the graph
	std::vector<Pass> passes;							// All render passes referenced in the graph
	std::vector<size_t> executionOrder;					// Optimal execution order of passes based on dependencies

	// Synchronization management without needing manual barriers between passes. 
	// Each pass can signal a semaphore when it finishes, and the next pass can wait on that semaphore before starting.
	std::vector<Semaphore> semaphores;
	std::vector<std::pair<size_t, size_t>> semaphoreSignalWaitPairs;  // (signaling pass, waiting pass)

	RenderBackendContext& renderBackendContext; // Reference to the rendering backend context for resource management and command submission
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERGRAPH_RENDERGRAPH_HPP