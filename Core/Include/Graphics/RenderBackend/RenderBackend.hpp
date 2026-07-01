#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_RENDERBACKEND_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_RENDERBACKEND_HPP

#include "Engine/PlatformDefinitions.hpp"
#include "RenderBackendConstants.hpp"
#include "Graphics/ResourceManager/ResourceManager.hpp"
#include "Utils/ResourceDeletionQueue.hpp"
#include "Utils/Singleton.hpp"
#include "Utils/Hash.hpp"

#include "Graphics/Buffer.hpp"
#include "Graphics/GraphicsEnums.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/Swapchain.hpp"
#include "Graphics/Descriptors.hpp"
#include "Graphics/Pipeline.hpp"
#include "Graphics/CommandBuffer.hpp"
#include "Graphics/Shader.hpp"
#include "Misc/GeometryTypes.hpp"

#include <unordered_set>
#include <unordered_map>

/*
 * RenderBackend is a Graphics API agnostic interface responsible 
 * for the creation, usage and destruction of graphics API device and resources.
 * 
 * Graphics API specific implementation is derived in classes
 * having "RenderBackendApiName" naming convention.
 * 
 */

class RenderBackend
{
public:
	const char* debugName = "Unknown API";

	std::unique_ptr<Swapchain> swapchain;
	static inline Texture defaultTexture;
	static inline ImageDescriptor defaultImageDescriptor;

	/* Given a shader filename, stores the resource handles of all pipelines using it */
	std::unordered_map<const char*, std::unordered_set<GraphicsPipeline*>> graphicsPipelinesUsingShader;
	std::unordered_map<const char*, std::unordered_set<ComputePipeline*>> computePipelinesUsingShader;
	std::unordered_map<const char*, Shader*> shaderFilenameToShader;

protected:
	static inline uint32_t m_CurrentFrameIndex = 0;
	static inline uint32_t m_SubmittedFramesCount = 0;

	ResouceDeletionQueue m_deletionQueue;

	void createDefaultResources();


public:
	virtual bool Init() = 0;
	virtual void Cleanup() = 0;

	virtual CommandBuffer BeginFrameCommandBuffer(QueueFamily queueFamily) = 0;
	virtual void submitFrameCommandBuffer(QueueFamily queueFamily) = 0;
	virtual void acquireNextSwapchainImage() = 0;
	virtual void presentSwapchainImage() = 0;
	virtual void beginRenderPass(const std::span<RenderPassAttachment>& attachments) = 0;
	virtual void BeginRenderPassSwapchain() = 0;
	virtual void endRenderPass() = 0;
	
	/* Synchronization */
	virtual void AddImageMemoryBarrier(CommandBuffer& cmdBuffer, Texture& texture, ImageLayout newImageLayout) = 0;

	/* An execution dependency is a pipeline barrier without any memory access dependency flags */
	virtual void AddExecutionDependency(CommandBuffer& cmdBuffer, PipelineStage srcStage, PipelineStage dstStage) = 0;

	virtual void BindPipeline(const CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) = 0;
	virtual void BindPipeline(const CommandBuffer& cmdBuffer, const ComputePipeline& computePipeline) = 0;
	virtual bool RecompileShader(const char* filename) = 0;

	static constexpr uint32_t GetCurrentFrameIndex() { return m_CurrentFrameIndex; }
	static constexpr uint32_t getSubmittedFramesCount() { return m_SubmittedFramesCount; }

	virtual void BindVertexBuffer(const CommandBuffer& cmdBuffer, const Buffer& vertexBuffer) = 0;
	virtual void BindIndexBuffer(const CommandBuffer& cmdBuffer, const Buffer& indexBuffer) = 0;
	virtual void BindDescriptorSet(const CommandBuffer& cmdBuffer, uint32_t setIndex, const GraphicsPipeline& graphicsPipeline, const DescriptorSet& descriptorSet) = 0;
	virtual void BindDescriptorSet(const CommandBuffer& cmdBuffer, uint32_t setIndex, const ComputePipeline& graphicsPipeline, const DescriptorSet& descriptorSet) = 0;
	virtual void* MapBuffer(Buffer& buffer, uint64_t offsetBytes, uint64_t sizeBytes) = 0;
	virtual void UnmapBuffer(Buffer& buffer) = 0;

	/* Return the API specific object handles corresponding to the generic object */
	virtual void const * getApiTexture(const Texture& texture) = 0;
	virtual void const * getApiSampler(const Sampler& sampler) = 0;

	/* Waits for the GPU to complete work on all its the queues and become idle */
	virtual void WaitIdleGPU() = 0;

	/* Draw commands */
	virtual void Draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) = 0;
	virtual void DrawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, uint32_t firstInstance) = 0;
	virtual void Dispatch(const CommandBuffer& cmdBuffer, uint32_t numWorkgroupsX, uint32_t numWorkgroupsY, uint32_t numWorkgroupsZ) = 0;

	/* Pipeline state setting commands */
	virtual void SetViewports(uint32_t viewportCount, const ViewportDesc viewportDescs[MAX_VIEWPORTS]) = 0;
	virtual void SetScissors(uint32_t scissorCount, const Rect scissorDescs[MAX_SCISSORS]) = 0;
	/* Modifies the rasterizer state */
	virtual void SetPolygonMode(const CommandBuffer& cmdBuffer, PolygonMode polygonMode) = 0;
	virtual void PushConstants(const CommandBuffer& cmdBuffer, const GraphicsPipeline& pipeline, ShaderStage shaderStage, uint32_t offsetPushConstantRange, uint32_t sizePushConstantRange, void* pushConstantDataPtr) = 0;
	virtual void PushConstants(const CommandBuffer& cmdBuffer, const ComputePipeline& pipeline, ShaderStage shaderStages, uint32_t offsetPushConstantRange, uint32_t sizePushConstantRange, void const * pushConstantDataPtr) = 0;

	/* Creates a swapchain
	 *
	 * param[in,out] swapchainDesc The swapchain description and object wrapper
	 * param[in]     window        The handle to the window
	 *
	 * return True if resource was created, False if not
	 */
	virtual bool CreateSwapchain(Swapchain& swapchain, WindowHandle window) = 0;

	/* Creates a texture stored inside the provided Texture object wrapper
	*
	* param[in, out] texture		 The texture description and API object wrapper
	* param[in]		 initialData	 The texture's initial data
	* param[in]		 initialDataSize The initial data size in bytes
	* param[in]		 generateMipMaps Whether or not to compute the mip level count and generate the mipmaps 
	*
	*/
	virtual void CreateTexture(Texture& texture, void* initialData, uint64_t initialDataSize, bool generateMipMaps) = 0;

	/* Creates an empty buffer
	 *
	 * param[in, out] buffer			 The buffer description and API object wrapper
	 * param[in]		 initialData	 The buffer's initial data
	 * param[in]		 initialDataSize The initial data size in bytes
	 *
	 */
	virtual void CreateBuffer(Buffer& buffer) = 0;

	/* Creates a buffer and initiliazes it with specified data
	 *
	 * param[in, out]	 buffer			 The buffer description and API object wrapper
	 * param[in]		 initialData	 The buffer's initial data
	 * param[in]		 initialDataSize The initial data size in bytes
	 *
	 */
	virtual void CreateBuffer(Buffer& buffer, const void* initialData, uint64_t initialDataSize) = 0;

	/* Copies a buffer onto another
	 *
	 * param[in] src The copy source
	 * param[in] dst The copy destination
	 * param[in] srcOffset The offset in bytes in source buffer for the copy 
	 * param[in] dstOffset The offset in bytes in destination buffer for the copy
	 * param[in] copySize  The copy size in bytes
	 *
	 */
	virtual void CopyBuffer(const Buffer& src, const Buffer& dst, uint64_t srcOffset, uint64_t dstOffset, uint64_t copySize) = 0;

	/* Creates a shader inside the provided Shader object
	 *
	 * param[in, out] shader			 The shader description and API object wrapper
	 *
	 * return True if resource was created, False if not
	 */
	virtual bool CreateShader(Shader& shader) = 0;

	/* Creates a graphics pipeline
	 *
	 * param[in, out] graphicsPipeline The graphics pipeline wrapper
	 *
	 */
	virtual bool CreateGraphicsPipeline(GraphicsPipeline& graphicsPipeline) = 0;

	/* Creates a texture sampler from a descriptor
	 *
	 * param[in, out] sampler The sampler wrapper
	 *
	 */
	virtual void GetOrCreateSampler(Sampler& sampler) = 0;

	/* Creates a texture sampler from a sampler type
	 *
	 * param[in, out] sampler The sampler wrapper
	 *
	 */
	Sampler const & GetOrCreateSampler(const SamplerType& samplerType);

	/* Creates a compute pipeline
	 *
	 * param[in, out] computePipeline The compute pipeline wrapper
	 *
	 */
	virtual void CreateComputePipeline(ComputePipeline& computePipeline) = 0;

	/* Creates a descriptor set
	 *
	 * param[in, out] descriptorSet The descriptor set wrapper
	 * 
	 * Note : Only creates the descriptor set, doesn't update it on creation.
	 *
	 */
	virtual void CreateDescriptorSet(DescriptorSet& descriptorSet) = 0;
	virtual void CreateDescriptorSetLayout(DescriptorSetLayout& layout) = 0;
	virtual void UpdateDescriptorSet(DescriptorSet& descriptorSet) = 0;

	virtual void BeginSingleUseCommandBuffer(CommandBuffer& cmdBuffer, QueueFamily queueFamily) = 0;
	virtual void submitSingleUseCommandBuffer(CommandBuffer cmdBuffer, QueueFamily queueFamily) = 0;

	virtual ~RenderBackend() = default;

	virtual void pushToDeletionQueue(const std::function<void()>& destroyFunctionCall) { m_deletionQueue.push(destroyFunctionCall); };

};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_RENDERBACKEND_HPP
