#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANRENDERBACKEND_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANRENDERBACKEND_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Graphics/RenderBackend/RenderBackend.hpp"
#include "Graphics/RenderBackend/Vulkan/VulkanContext.hpp"
#include "Misc/GeometryTypes.hpp"
#include "Graphics/Descriptors.hpp"
#include "Graphics/DescriptorSet.hpp"
#include "Graphics/RenderPass.hpp"
#include "Graphics/Shader.hpp"
#include "Graphics/Swapchain.hpp"
#include "Graphics/Pipeline.hpp"
#include "VulkanCommandBuffer.hpp"
#include "VulkanBuffer.hpp"
#include "VulkanTexture.hpp"
#include "VulkanGraphicsPipeline.hpp"
#include "VulkanShader.hpp"
#include "VulkanSampler.hpp"
#include "VulkanDescriptorSet.hpp"
#include "VulkanComputePipeline.hpp"

class VulkanRenderBackend : public RenderBackend
{
public:
    virtual bool Init() final override;
    virtual void Cleanup() final override;

    virtual CommandBuffer BeginFrameCommandBuffer(QueueFamily queueFamily) final override;
    virtual void submitFrameCommandBuffer(QueueFamily queueFamily) final override;
    virtual void beginRenderPass(const std::span<RenderPassAttachment>& attachments) final override;
    virtual void BeginRenderPassSwapchain() final override;
    virtual void endRenderPass() final override;
    virtual void AddImageMemoryBarrier(CommandBuffer& cmdBuffer, Texture& texture, ImageLayout newImageLayout);

    virtual void AddExecutionDependency(CommandBuffer& cmdBuffer, PipelineStage srcStage, PipelineStage dstStage) final override;
    virtual void WaitIdleGPU() final override;
    virtual void BindPipeline(const CommandBuffer& cmdBuffer, const GraphicsPipeline& graphicsPipeline) final override;
    virtual void BindPipeline(const CommandBuffer& cmdBuffer, const ComputePipeline& computePipeline) final override;
    virtual bool RecompileShader(const char* shaderFilename) final override;
    virtual void BindVertexBuffer(const CommandBuffer& cmdBuffer, const Buffer& vertexBuffer);
    virtual void BindIndexBuffer(const CommandBuffer& cmdBuffer, const Buffer& indexBuffer);
    virtual void BindDescriptorSet(const CommandBuffer& cmdBuffer, uint32_t setIndex, const GraphicsPipeline& graphicsPipeline, const DescriptorSet& descriptorSet) final override;
    virtual void BindDescriptorSet(const CommandBuffer& cmdBuffer, uint32_t setIndex, const ComputePipeline& graphicsPipeline, const DescriptorSet& descriptorSet) final override;

    virtual void CopyBuffer(const Buffer& src, const Buffer& dst, uint64_t srcOffset, uint64_t dstOffset, uint64_t copySize)  final override;
    virtual bool CreateSwapchain(Swapchain& desc, WindowHandle window) final override;
    virtual void CreateTexture(Texture& texture, void* initialData, uint64_t initialDataSize, bool generateMipMaps) final override;
    virtual void CreateBuffer(Buffer& buffer, const void* initialData, uint64_t initialDataSize) final override;
    virtual void CreateBuffer(Buffer& buffer) final override;
    virtual bool CreateShader(Shader& shader) final override;
    virtual bool CreateGraphicsPipeline(GraphicsPipeline& graphicsPipeline) final override;

    virtual void CreateComputePipeline(ComputePipeline& computePipeline) final override;
    virtual void CreateDescriptorSet(DescriptorSet& descriptorSet) final override;
    virtual void UpdateDescriptorSet(DescriptorSet& descriptorSet) final override;

    virtual void CreateDescriptorSetLayout(DescriptorSetLayout& layout) final override;

    virtual void const * getApiTexture(const Texture& texture) final override;
    virtual void const * getApiSampler(const Sampler& sampler) final override;

    /* Draw commands */
    virtual void Draw(uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance) final override;
    virtual void DrawIndexed(uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, uint32_t firstInstance) final override;
    virtual void Dispatch(const CommandBuffer& cmdBuffer, uint32_t numWorkgroupsX, uint32_t numWorkgroupsY, uint32_t numWorkgroupsZ) final override;

    /* State commands */
    virtual void SetViewports(uint32_t viewportCount, const ViewportDesc viewportDescs[MAX_VIEWPORTS]) final override;
    virtual void SetScissors(uint32_t scissorCount, const Rect scissorDescs[MAX_SCISSORS]) final override;
    virtual void SetPolygonMode(const CommandBuffer& cmdBuffer, PolygonMode polygonMode) final override;
    virtual void PushConstants(const CommandBuffer& cmdBuffer, const GraphicsPipeline& pipeline, ShaderStage shaderStage, uint32_t offsetPushConstantRange, uint32_t sizePushConstantRange, void* pushConstantDataPtr) final override;
    virtual void PushConstants(const CommandBuffer& cmdBuffer, const ComputePipeline& pipeline, ShaderStage shaderStages, uint32_t offsetPushConstantRange, uint32_t sizePushConstantRange, void const * pushConstantDataPtr) final override;

    /* Instant submit commands */
    void BeginSingleUseCommandBuffer(CommandBuffer& cmdBuffer, QueueFamily queueFamily) final override;
    void submitSingleUseCommandBuffer(CommandBuffer cmdBuffer, QueueFamily queueFamily) final override;

    /* Buffer */
    virtual void* MapBuffer(Buffer& buffer, uint64_t offsetBytes, uint64_t sizeBytes) final override;
    virtual void UnmapBuffer(Buffer& buffer) final override;

    VulkanContext GetVulkanContext() const;

	~VulkanRenderBackend() final override;
protected:

    virtual void GetOrCreateSampler(Sampler& sampler) final override;

    /* The vulkan swapchain */
    std::unique_ptr<VulkanSwapchain> m_vkSwapchain;


    virtual void acquireNextSwapchainImage() final override;
    virtual void presentSwapchainImage() final override;
    bool m_isRenderingToSwapchain = false;

    /*
     *  Internal functions
     */
    ResourceHandle CreateVulkanBuffer(const char* debugName, BufferDesc desc);
    ResourceHandle CreateVulkanImage(const char* debugName, TextureDesc desc);
    ResourceHandle CreateVulkanShaderModule(const char* debugName, const ShaderDesc& desc);
    bool CompileVulkanShaderModule(VulkanShader& vkShader, ShaderStage stage);

    ResourceHandle CreateVulkanGraphicsPipeline(const char* debugName, const GraphicsPipelineDesc& desc);
    ResourceHandle CreateVulkanSampler(const char* debugName, const SamplerDesc& desc);
    ResourceHandle CreateVulkanComputePipeline(const char* debugName, const ComputePipelineDesc& desc);
    ResourceHandle CreateVulkanDescriptorSetLayout(const char* debugName, const DescriptorSetLayout& layout);
    ResourceHandle CreateVulkanDescriptorSet(const char* debugName, DescriptorSet& descriptorSet);
    ResourceHandle CreateVulkanDescriptorPool(const char* debugName, const DescriptorPoolDesc& desc);
    virtual void UpdateVulkanDescriptorSet(const VulkanDescriptorSet& vulkanDescriptorSet, const DescriptorSet& descriptorSet);

    
    bool CreateVulkanContext();
    VulkanContext m_VulkanContext;
    bool isVulkanContextCreated = false;

	/*
     *	A Frame describes the set of rendering resources that the GPU and CPU can work on.
     */
	struct Frame
	{
		/* Stores the command buffers for each queue family */
        std::array<ResourceHandle, QueueFamily::QF_COUNT> cmdBufferHandle = { ResourceHandle::InvalidHandle() };
        std::array<VkCommandPool, QueueFamily::QF_COUNT> cmdPool = { VK_NULL_HANDLE };

		/* Signaled by vkAcquireNextImageKHR when a presentable image is acquired/available */
        VkSemaphore imageAcquiredSemaphore = VK_NULL_HANDLE;

        /* Signaled by vkQueueSubmit when submitted command buffer has completed execution */
        std::array<VkFence, QueueFamily::QF_COUNT> cmdBufferCompletedExecutionFence = { VK_NULL_HANDLE };
        VkSemaphore queueSubmitSemaphore = VK_NULL_HANDLE;
	};

    void createSingleUseCmdBuffers();

    std::array<VkCommandPool, QueueFamily::QF_COUNT> singleUseCmdBufferPool = { VK_NULL_HANDLE };
    std::array<VkCommandBuffer, QueueFamily::QF_COUNT> singleUseCmdBuffer = { VK_NULL_HANDLE };
    std::array<ResourceHandle, QueueFamily::QF_COUNT> singleUseCmdBufferHandle = { ResourceHandle::InvalidHandle() };

    VkFence singleUseCmdBufferFence = VK_NULL_HANDLE;

	/* 
     * Internal function creating the Vulkan resources needed by a frame
     */
    bool createVulkanFrames();
	std::array<Frame, NUM_FRAMES_IN_FLIGHT> m_frames;
    constexpr Frame& GetCurrentFrame() { return m_frames[m_CurrentFrameIndex]; };

    /* Holds the handles of all created vulkan graphics resources */
    ResourceManager<VulkanTexture> m_TextureManager;
    ResourceManager<VulkanGraphicsPipeline> m_GraphicsPipelineManager;
    ResourceManager<VulkanComputePipeline> m_ComputePipelineManager;
    ResourceManager<VulkanBuffer> m_BufferManager;
    ResourceManager<VulkanShader> m_ShaderManager;
    ResourceManager<VulkanSampler> m_SamplerManager;
    ResourceManager<VulkanDescriptorSet> m_DescriptorSetManager;
    ResourceManager<VulkanDescriptorSetLayout> m_DescriptorSetLayoutManager;
    ResourceManager<VulkanDescriptorPool> m_DescriptorPoolManager;
    ResourceManager<VulkanCommandBuffer> m_CommandBufferManager;
};

/* Helper functions converting generic graphics enum values to Vulkan
 * 
 */
static constexpr VkFormat ConvertFormat(Format format)
{
    switch (format)
    {
    case Format::R8G8B8A8_UNORM:
        return VK_FORMAT_R8G8B8A8_UNORM;
    case Format::D16_UNORM:
        return VK_FORMAT_D16_UNORM;
    case Format::D16_UNORM_S8_UINT:
        return VK_FORMAT_D16_UNORM_S8_UINT;
    case Format::D24_UNORM_S8_UINT:
        return VK_FORMAT_D24_UNORM_S8_UINT;
    case Format::D32_SFLOAT_S8_UINT:
        return VK_FORMAT_D32_SFLOAT_S8_UINT;
    case Format::S8_UINT:
        return VK_FORMAT_S8_UINT;
    case Format::R8_UINT:
        return VK_FORMAT_R8_UINT;
    case Format::R16G16_SFLOAT:
        return VK_FORMAT_R16G16_SFLOAT;
    case Format::R32G32_SFLOAT:
        return VK_FORMAT_R32G32_SFLOAT;
    case Format::R16G16B16_SFLOAT:
        return VK_FORMAT_R16G16B16_SFLOAT;
    case Format::R32G32B32_SFLOAT:
        return VK_FORMAT_R32G32B32_SFLOAT;
    case Format::R32G32B32A32_SFLOAT:
        return VK_FORMAT_R32G32B32A32_SFLOAT;
    case Format::R32G32_UINT:
        return VK_FORMAT_R32G32_UINT;
    case Format::R16G16_UNORM:
        return VK_FORMAT_R16G16_UNORM;
    case Format::R8_UNORM:
        return VK_FORMAT_R8_UNORM;
    case Format::R8G8_UNORM:
        return VK_FORMAT_R8G8_UNORM;
    case Format::R8G8B8A8_SRGB:
        return VK_FORMAT_R8G8B8A8_SRGB;
    case Format::R16G16B16A16_UNORM:
        return VK_FORMAT_R16G16B16A16_UNORM;
    }

    __debugbreak();
    return VK_FORMAT_UNDEFINED;
}

static constexpr VkColorSpaceKHR ConvertColorSpace(ColorSpace colorSpace)
{
    switch (colorSpace)
    {
    case ColorSpace::SRGB_NON_LINEAR:
        return VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    case ColorSpace::SCSRGB_HDR_LINEAR:
        return VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT;
    }

    return VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
}

static constexpr VkImageType ConvertImageType(ImageType imageType)
{
    switch (imageType)
    {
    case ImageType::TEXTURE_1D:
        return VK_IMAGE_TYPE_1D;
    case ImageType::TEXTURE_2D:
        return VK_IMAGE_TYPE_2D;
    case ImageType::TEXTURE_3D:
        return VK_IMAGE_TYPE_3D;
    }

    return VK_IMAGE_TYPE_2D;
}

static constexpr VkAttachmentLoadOp ConvertLoadOp(AttachmentLoadOp loadOp)
{
    switch (loadOp)
    {
    case AttachmentLoadOp::LOAD:
        return VK_ATTACHMENT_LOAD_OP_LOAD;
    case AttachmentLoadOp::CLEAR:
        return VK_ATTACHMENT_LOAD_OP_CLEAR;
    case AttachmentLoadOp::DONT_CARE:
        return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    }

    return VK_ATTACHMENT_LOAD_OP_NONE_EXT;
}

static constexpr VkAttachmentStoreOp ConvertStoreOp(AttachmentStoreOp storeOp)
{
    switch (storeOp)
    {
    case AttachmentStoreOp::STORE:
        return VK_ATTACHMENT_STORE_OP_STORE;
    case AttachmentStoreOp::DONT_CARE:
        return VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }

    return VK_ATTACHMENT_STORE_OP_NONE;
}

static constexpr VkImageLayout ConvertImageLayout(ImageLayout imageLayout)
{
    switch (imageLayout)
    {
    case UNDEFINED:
        return VK_IMAGE_LAYOUT_UNDEFINED;
    case GENERAL:
        return VK_IMAGE_LAYOUT_GENERAL;
    case COLOR_ATTACHMENT:
        return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    case DEPTH_STENCIL_ATTACHMENT:
        return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    case DEPTH_STENCIL_READ_ONLY:
        return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    case SHADER_READ_ONLY:
        return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    case TRANSFER_SRC:
        return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    case TRANSFER_DST:
        return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    case DEPTH_ATTACHMENT:
        return VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    }

    return VK_IMAGE_LAYOUT_UNDEFINED;
}

static constexpr VkShaderStageFlagBits ConvertShaderStage(ShaderStage shaderStage)
{
    switch (shaderStage)
    {
    case ShaderStage::SHADER_STAGE_VERTEX:
        return VK_SHADER_STAGE_VERTEX_BIT;
    case ShaderStage::SHADER_STAGE_FRAGMENT:
        return VK_SHADER_STAGE_FRAGMENT_BIT;
    case ShaderStage::SHADER_STAGE_COMPUTE:
        return VK_SHADER_STAGE_COMPUTE_BIT;
    case ShaderStage::SHADER_STAGE_ALL:
        return VK_SHADER_STAGE_ALL;
    }

    return VK_SHADER_STAGE_ALL;
}

static constexpr VkShaderStageFlags ConvertShaderStageFlags(ShaderStage shaderStages)
{
    uint32_t vkShaderStages = 0;

    if (((unsigned)shaderStages & ShaderStageFlag::SHADER_STAGE_VERTEX) == ShaderStageFlag::SHADER_STAGE_VERTEX)
    {
        vkShaderStages |= VK_SHADER_STAGE_VERTEX_BIT;
    }
    if (((unsigned)shaderStages & ShaderStageFlag::SHADER_STAGE_FRAGMENT) == ShaderStageFlag::SHADER_STAGE_FRAGMENT)
    {
        vkShaderStages |= VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    if (((unsigned)shaderStages & ShaderStageFlag::SHADER_STAGE_COMPUTE) == ShaderStageFlag::SHADER_STAGE_COMPUTE)
    {
        vkShaderStages |= VK_SHADER_STAGE_COMPUTE_BIT;
    }

    return static_cast<VkShaderStageFlagBits>(vkShaderStages);
}

static constexpr VkCullModeFlags ConvertCullMode(CullMode cullMode)
{
    switch (cullMode)
    {
    case CullMode::NONE:
        return VK_CULL_MODE_NONE;
    case CullMode::FRONT:
        return VK_CULL_MODE_FRONT_BIT;
    case CullMode::BACK:
        return VK_CULL_MODE_BACK_BIT;
    }

    return VK_CULL_MODE_NONE;
}

static constexpr VkFrontFace ConvertFrontFace(FrontFace frontFace)
{
    switch (frontFace)
    {
    case FrontFace::CLOCKWISE:
        return VK_FRONT_FACE_CLOCKWISE;
    case FrontFace::COUNTER_CLOCKWISE:
        return VK_FRONT_FACE_COUNTER_CLOCKWISE;
    }
    return VK_FRONT_FACE_COUNTER_CLOCKWISE;
}

static constexpr VkPolygonMode ConvertPolygonMode(PolygonMode fillMode)
{
    switch (fillMode)
    {
    case PolygonMode::FILL:
        return VK_POLYGON_MODE_FILL;
    case PolygonMode::LINE:
        return VK_POLYGON_MODE_LINE;
    case PolygonMode::POINT:
        return VK_POLYGON_MODE_POINT;
    }
    return VK_POLYGON_MODE_FILL;
}

static constexpr VkCompareOp ConvertCompareOp(CompareOp compareOp)
{
    switch (compareOp)
    {
    case CompareOp::NEVER:
        return VK_COMPARE_OP_NEVER;
    case CompareOp::LESS:
        return VK_COMPARE_OP_LESS;
    case CompareOp::EQUAL:
        return VK_COMPARE_OP_EQUAL;
    case CompareOp::LESS_EQUAL:
        return VK_COMPARE_OP_LESS_OR_EQUAL;
    case CompareOp::GREATER:
        return VK_COMPARE_OP_GREATER;
    case CompareOp::NOT_EQUAL:
        return VK_COMPARE_OP_NOT_EQUAL;
    case CompareOp::GREATER_EQUAL:
        return VK_COMPARE_OP_GREATER_OR_EQUAL;
    case CompareOp::ALWAYS:
        return VK_COMPARE_OP_ALWAYS;
    }

    return VK_COMPARE_OP_NEVER;
}

static constexpr VkStencilOp ConvertStencilOp(StencilOp stencilOp)
{
    switch (stencilOp)
    {
    case StencilOp::KEEP:
        return VK_STENCIL_OP_KEEP;
    case StencilOp::ZERO:
        return VK_STENCIL_OP_ZERO;
    case StencilOp::REPLACE:
        return VK_STENCIL_OP_REPLACE;
    case StencilOp::INCREMENT_AND_CLAMP:
        return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
    case StencilOp::DECREMENT_AND_CLAMP:
        return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
    case StencilOp::INVERT:
        return VK_STENCIL_OP_INVERT;
    case StencilOp::INCREMENT_AND_WRAP:
        return VK_STENCIL_OP_INCREMENT_AND_WRAP;
    case StencilOp::DECREMENT_AND_WRAP:
        return VK_STENCIL_OP_INCREMENT_AND_WRAP;
    }

    return VK_STENCIL_OP_KEEP;
}

static constexpr VkStencilOpState ConvertStencilOpState(StencilOpState stencilOpState)
{
    return 
    {
        .failOp = ConvertStencilOp(stencilOpState.stencilFailOp),
        .passOp = ConvertStencilOp(stencilOpState.stencilPassOp),
        .depthFailOp = ConvertStencilOp(stencilOpState.depthFailOp),
        .compareOp = ConvertCompareOp(stencilOpState.stencilCompareOp),
        .compareMask = stencilOpState.stencilReadMask,
        .writeMask = stencilOpState.stencilWriteMask,
        .reference = stencilOpState.stencilReference,
    };
}

static constexpr VkPrimitiveTopology ConvertPrimitiveTopology(PrimitiveTopology primitiveTopology)
{
    switch (primitiveTopology)
    {
    case PrimitiveTopology::POINT_LIST:
        return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    case PrimitiveTopology::LINE_LIST:
        return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    case PrimitiveTopology::LINE_STRIP:
        return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
    case PrimitiveTopology::TRIANGLE_LIST:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    case PrimitiveTopology::TRIANGLE_STRIP:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    case PrimitiveTopology::TRIANGLE_FAN:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
    case PrimitiveTopology::LINE_LIST_WITH_ADJACENCY:
        return VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY;
    case PrimitiveTopology::LINE_STRIP_WITH_ADJACENCY:
        return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY;
    case PrimitiveTopology::TRIANGLE_LIST_WITH_ADJACENCY:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY;
    case PrimitiveTopology::TRIANGLE_STRIP_WITH_ADJACENCY:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY;
    case PrimitiveTopology::PATCH_LIST:
        return VK_PRIMITIVE_TOPOLOGY_PATCH_LIST;
    }

    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
}

static constexpr VkLogicOp ConvertLogicOp(LogicOp logicOp)
{
    switch (logicOp)
    {
    case LogicOp::CLEAR:
        return VK_LOGIC_OP_CLEAR;
    case LogicOp::AND:
        return VK_LOGIC_OP_AND;
    case LogicOp::AND_REVERSE:
        return VK_LOGIC_OP_AND_REVERSE;
    case LogicOp::COPY:
        return VK_LOGIC_OP_COPY;
    case LogicOp::AND_INVERTED:
        return VK_LOGIC_OP_AND_INVERTED;
    case LogicOp::NO_OP:
        return VK_LOGIC_OP_NO_OP;
    case LogicOp::XOR:
        return VK_LOGIC_OP_XOR;
    case LogicOp::OR:
        return VK_LOGIC_OP_OR;
    case LogicOp::NOR:
        return VK_LOGIC_OP_NOR;
    case LogicOp::EQUIVALENT:
        return VK_LOGIC_OP_EQUIVALENT;
    case LogicOp::INVERT:
        return VK_LOGIC_OP_INVERT;
    case LogicOp::OR_REVERSE:
        return VK_LOGIC_OP_OR_REVERSE;
    case LogicOp::COPY_INVERTED:
        return VK_LOGIC_OP_COPY_INVERTED;
    case LogicOp::OR_INVERTED:
        return VK_LOGIC_OP_OR_INVERTED;
    case LogicOp::NAND:
        return VK_LOGIC_OP_NAND;
    case LogicOp::SET:
        return VK_LOGIC_OP_SET;
    }
    
    return VK_LOGIC_OP_NO_OP;
}
static constexpr VkBlendFactor ConvertBlendFactor(BlendFactor blendFactor)
{
    switch (blendFactor)
    {
    case BlendFactor::ZERO:
        return VK_BLEND_FACTOR_ZERO;
    case BlendFactor::ONE:
        return VK_BLEND_FACTOR_ONE;
    case BlendFactor::SRC_COLOR:
        return VK_BLEND_FACTOR_SRC_COLOR;
    case BlendFactor::ONE_MINUS_SRC_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case BlendFactor::DST_COLOR:
        return VK_BLEND_FACTOR_DST_COLOR;
    case BlendFactor::ONE_MINUS_DST_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case BlendFactor::SRC_ALPHA:
        return VK_BLEND_FACTOR_SRC_ALPHA;
    case BlendFactor::ONE_MINUS_SRC_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case BlendFactor::DST_ALPHA:
        return VK_BLEND_FACTOR_DST_ALPHA;
    case BlendFactor::ONE_MINUS_DST_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case BlendFactor::CONSTANT_COLOR:
        return VK_BLEND_FACTOR_CONSTANT_COLOR;
    case BlendFactor::ONE_MINUS_CONSTANT_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    case BlendFactor::CONSTANT_ALPHA:
        return VK_BLEND_FACTOR_CONSTANT_ALPHA;
    case BlendFactor::ONE_MINUS_CONSTANT_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
    case BlendFactor::SRC_ALPHA_SATURATE:
        return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    case BlendFactor::SRC1_COLOR:
        return VK_BLEND_FACTOR_SRC1_COLOR;
    case BlendFactor::ONE_MINUS_SRC1_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR;
    case BlendFactor::SRC1_ALPHA:
        return VK_BLEND_FACTOR_SRC1_ALPHA;
    case BlendFactor::ONE_MINUS_SRC1_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA;
    }

    return VK_BLEND_FACTOR_ONE;
}

static constexpr VkBlendOp ConvertBlendOp(BlendOp blendOp)
{
    switch (blendOp)
    {
    case BlendOp::ADD:
        return VK_BLEND_OP_ADD;
    case BlendOp::SUBTRACT:
        return VK_BLEND_OP_SUBTRACT;
    case BlendOp::REVERSE_SUBTRACT:
        return VK_BLEND_OP_REVERSE_SUBTRACT;
    case BlendOp::MIN:
        return VK_BLEND_OP_MIN;
    case BlendOp::MAX:
        return VK_BLEND_OP_MAX;
    }

    return VK_BLEND_OP_ADD;
}

static constexpr VkColorComponentFlags ConvertColorComponent(ColorComponent colorComponent)
{
    return static_cast<VkColorComponentFlags>(colorComponent);
}

static constexpr VkPipelineColorBlendAttachmentState ConvertColorBlendAttachmentDesc(ColorBlendAttachmentDesc colorBlendAttachmentDesc)
{
    return
    {
        .blendEnable = colorBlendAttachmentDesc.enableBlend,
        .srcColorBlendFactor = ConvertBlendFactor(colorBlendAttachmentDesc.srcColorBlendFactor),
        .dstColorBlendFactor = ConvertBlendFactor(colorBlendAttachmentDesc.dstColorBlendFactor),
        .colorBlendOp = ConvertBlendOp(colorBlendAttachmentDesc.colorBlendOp),
        .srcAlphaBlendFactor = ConvertBlendFactor(colorBlendAttachmentDesc.srcAlphaBlendFactor),
        .dstAlphaBlendFactor = ConvertBlendFactor(colorBlendAttachmentDesc.dstAlphaBlendFactor),
        .alphaBlendOp = ConvertBlendOp(colorBlendAttachmentDesc.alphaBlendOp),
        .colorWriteMask = ConvertColorComponent(colorBlendAttachmentDesc.colorWriteMask),
    };
}

/*
    Finds a type of memory that satisfies the memory requirements in 'memoryTypeBitsRequirement'

    param[in] pMemoryProperties         Array of memory types supported by the physical device
    param[in] memoryTypeBitsRequirement Bitmask returned by vkGet*MemoryRequirements where each set bit corresponds to a supported memory type for the resource
    param[in] requiredProperties        Memory type for which we want to find the index

    returns the index corresponding to the requested memory type, or -1 if none could be found

    https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPhysicalDeviceMemoryProperties.html
*/
static int32_t findMemoryTypeIndex(const VkPhysicalDeviceMemoryProperties* pMemoryProperties, uint32_t memoryTypeBitsRequirement, VkMemoryPropertyFlags requiredProperties)
{
    const uint32_t memoryCount = pMemoryProperties->memoryTypeCount;
    for (uint32_t memoryIndex = 0; memoryIndex < memoryCount; ++memoryIndex) 
    {
        // Is the current memory type required ?
        const uint32_t memoryTypeBits = (1 << memoryIndex);
        const bool isRequiredMemoryType = memoryTypeBitsRequirement & memoryTypeBits;

        // Does the current memory type have the required properties ?
        const VkMemoryPropertyFlags memoryTypeProperties =
            pMemoryProperties->memoryTypes[memoryIndex].propertyFlags;
        const bool hasRequiredProperties =
            (memoryTypeProperties & requiredProperties) == requiredProperties;

        if (isRequiredMemoryType && hasRequiredProperties)
            return static_cast<int32_t>(memoryIndex);
    }

    // Failed to find memory type
    return -1;
}

static constexpr VkImageAspectFlags ConvertImageAspect(ImageAspect imageAspect)
{
    VkImageAspectFlags vkImageAspect = 0;

    if ((imageAspect & ASPECT_COLOR) == ASPECT_COLOR)
    {
        vkImageAspect |= VK_IMAGE_ASPECT_COLOR_BIT;

    }
    if ((imageAspect & ASPECT_DEPTH) == ASPECT_DEPTH)
    {
        vkImageAspect |= VK_IMAGE_ASPECT_DEPTH_BIT;

    }
    if ((imageAspect & ASPECT_STENCIL) == ASPECT_STENCIL)
    {
        vkImageAspect |= VK_IMAGE_ASPECT_STENCIL_BIT;

    }

    return vkImageAspect;
}

static constexpr VkAccessFlags GetAccessTypeFromLayout(VkImageLayout imageLayout)
{
    switch (imageLayout)
    {
    case VK_IMAGE_LAYOUT_UNDEFINED:
        return VK_ACCESS_NONE;
    case VK_IMAGE_LAYOUT_GENERAL:
        return VK_ACCESS_NONE;
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        return VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        return VK_ACCESS_SHADER_READ_BIT;
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        return VK_ACCESS_TRANSFER_READ_BIT;
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        return VK_ACCESS_TRANSFER_WRITE_BIT;
    case VK_IMAGE_LAYOUT_PREINITIALIZED:
        return VK_ACCESS_NONE;
    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    case VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    case VK_IMAGE_LAYOUT_STENCIL_READ_ONLY_OPTIMAL:
        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    case VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL:
        return VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
    case VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL:
        return VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_VIDEO_DECODE_DST_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_VIDEO_DECODE_SRC_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_VIDEO_DECODE_DPB_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_VIDEO_ENCODE_DST_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_VIDEO_ENCODE_SRC_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_VIDEO_ENCODE_DPB_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_ATTACHMENT_FEEDBACK_LOOP_OPTIMAL_EXT:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_SHADING_RATE_OPTIMAL_NV:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_STENCIL_READ_ONLY_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL_KHR:
        //    return VK_ACCESS_NONE;
        //case VK_IMAGE_LAYOUT_MAX_ENUM:
        //    return VK_ACCESS_NONE;
        //default:
    }

    return VK_ACCESS_NONE;
}

static constexpr VkPipelineStageFlags GetPipelineStageFromLayout(VkImageLayout imageLayout)
{
    //VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT = 0x00000001,
    //VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT = 0x00000002,
    //VK_PIPELINE_STAGE_VERTEX_INPUT_BIT = 0x00000004,
    //VK_PIPELINE_STAGE_VERTEX_SHADER_BIT = 0x00000008,
    //VK_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER_BIT = 0x00000010,
    //VK_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER_BIT = 0x00000020,
    //VK_PIPELINE_STAGE_GEOMETRY_SHADER_BIT = 0x00000040,
    //VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT = 0x00000080,
    //VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT = 0x00000100,
    //VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT = 0x00000200,
    //VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT = 0x00000400,
    //VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT = 0x00000800,
    //VK_PIPELINE_STAGE_TRANSFER_BIT = 0x00001000,
    //VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT = 0x00002000,
    //VK_PIPELINE_STAGE_HOST_BIT = 0x00004000,
    //VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT = 0x00008000,
    //VK_PIPELINE_STAGE_ALL_COMMANDS_BIT = 0x00010000,
    //VK_PIPELINE_STAGE_NONE = 0,
    //VK_PIPELINE_STAGE_TRANSFORM_FEEDBACK_BIT_EXT = 0x01000000,
    //VK_PIPELINE_STAGE_CONDITIONAL_RENDERING_BIT_EXT = 0x00040000,
    //VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR = 0x02000000,
    //VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR = 0x00200000,
    //VK_PIPELINE_STAGE_FRAGMENT_DENSITY_PROCESS_BIT_EXT = 0x00800000,
    //VK_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR = 0x00400000,
    //VK_PIPELINE_STAGE_COMMAND_PREPROCESS_BIT_NV = 0x00020000,
    //VK_PIPELINE_STAGE_TASK_SHADER_BIT_EXT = 0x00080000,
    //VK_PIPELINE_STAGE_MESH_SHADER_BIT_EXT = 0x00100000,
    //VK_PIPELINE_STAGE_SHADING_RATE_IMAGE_BIT_NV = VK_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR,
    //VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_NV = VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
    //VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_NV = VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
    //VK_PIPELINE_STAGE_TASK_SHADER_BIT_NV = VK_PIPELINE_STAGE_TASK_SHADER_BIT_EXT,
    //VK_PIPELINE_STAGE_MESH_SHADER_BIT_NV = VK_PIPELINE_STAGE_MESH_SHADER_BIT_EXT,
    //VK_PIPELINE_STAGE_NONE_KHR = VK_PIPELINE_STAGE_NONE,
    //VK_PIPELINE_STAGE_FLAG_BITS_MAX_ENUM = 0x7FFFFFFF

if (imageLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
{
    return VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
}

if (imageLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL ||
    imageLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL ||
    imageLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL ||
    imageLayout == VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL ||
    imageLayout == VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL ||
    imageLayout == VK_IMAGE_LAYOUT_STENCIL_READ_ONLY_OPTIMAL)
{
    return VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
}

if (imageLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL ||
    imageLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
{
    return VK_PIPELINE_STAGE_TRANSFER_BIT;
}

if (imageLayout == VK_IMAGE_LAYOUT_UNDEFINED)
{
    return VK_PIPELINE_STAGE_NONE;
}


if (imageLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
{
    return VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
}

if (imageLayout == VK_IMAGE_LAYOUT_GENERAL)
{
    return VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
}

ENGINE_ASSERT(false);

return VK_PIPELINE_STAGE_NONE;
}

static constexpr VkDescriptorType ConvertDescriptorType(DescriptorType descriptorType)
{
    switch (descriptorType)
    {
    case DescriptorType::SAMPLER:
        return VK_DESCRIPTOR_TYPE_SAMPLER;
    case DescriptorType::COMBINED_IMAGE_SAMPLER:
        return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    case DescriptorType::SAMPLED_IMAGE:
        return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    case DescriptorType::STORAGE_IMAGE:
        return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    case DescriptorType::UNIFORM_TEXEL_BUFFER:
        return VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
    case DescriptorType::STORAGE_TEXEL_BUFFER:
        return VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER;
    case DescriptorType::UNIFORM_BUFFER:
        return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    case DescriptorType::STORAGE_BUFFER:
        return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    case DescriptorType::UNIFORM_BUFFER_DYNAMIC:
        return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    case DescriptorType::STORAGE_BUFFER_DYNAMIC:
        return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
    case DescriptorType::INPUT_ATTACHMENT:
        return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
    }

    return VK_DESCRIPTOR_TYPE_SAMPLER;
}

static constexpr VkDescriptorSetLayoutBinding ConvertDescriptorSetLayoutBinding(const DescriptorBinding& descriptorBinding)
{
    return
    {
        .binding = descriptorBinding.bindingNumber,
        .descriptorType = ConvertDescriptorType(descriptorBinding.descriptorType),
        .descriptorCount = descriptorBinding.descriptorCount,
        .stageFlags = ConvertShaderStageFlags(descriptorBinding.shaderStages),
    };
}


static constexpr VkBufferUsageFlags ConvertBufferUsageFlags(BufferUsage bufferUsage)
{
    uint32_t usageFlags = 0;

    if ((bufferUsage & BufferUsage::BU_TRANSFER_SRC) == BufferUsage::BU_TRANSFER_SRC)
    {
        usageFlags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_TRANSFER_DST) == BufferUsage::BU_TRANSFER_DST)
    {
        usageFlags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_UNIFORM_TEXEL_BUFFER) == BufferUsage::BU_UNIFORM_TEXEL_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_STORAGE_TEXEL_BUFFER) == BufferUsage::BU_STORAGE_TEXEL_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_STORAGE_TEXEL_BUFFER_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_UNIFORM_BUFFER) == BufferUsage::BU_UNIFORM_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_STORAGE_BUFFER) == BufferUsage::BU_STORAGE_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_INDEX_BUFFER) == BufferUsage::BU_INDEX_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_VERTEX_BUFFER) == BufferUsage::BU_VERTEX_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    }
    if ((bufferUsage & BufferUsage::BU_INDIRECT_BUFFER) == BufferUsage::BU_INDIRECT_BUFFER)
    {
        usageFlags |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    }

    return static_cast<VkBufferUsageFlags>(usageFlags);
}

static constexpr VkImageUsageFlags ConvertImageUsageFlags(ImageUsage imageUsage)
{
    VkImageUsageFlags imageUsageFlags = 0;

    if ((imageUsage & ImageUsage::USAGE_COLOR_ATTACHMENT) == ImageUsage::USAGE_COLOR_ATTACHMENT)
    {
        imageUsageFlags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    }
    if ((imageUsage & ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT) == ImageUsage::USAGE_DEPTH_STENCIL_ATTACHMENT)
    {
        imageUsageFlags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    }
    if ((imageUsage & ImageUsage::USAGE_SAMPLED) == ImageUsage::USAGE_SAMPLED)
    {
        imageUsageFlags |= VK_IMAGE_USAGE_SAMPLED_BIT;
    }
    if ((imageUsage & ImageUsage::USAGE_STORAGE) == ImageUsage::USAGE_STORAGE)
    {
        imageUsageFlags |= VK_IMAGE_USAGE_STORAGE_BIT;
    }
    if ((imageUsage & ImageUsage::USAGE_TRANSFER_DST) == ImageUsage::USAGE_TRANSFER_DST)
    {
        imageUsageFlags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    }

    return imageUsageFlags;
}

static constexpr VkMemoryPropertyFlags ConvertMemoryPropertyFlags(MemoryType memoryType)
{
    VkMemoryPropertyFlags memoryPropertyFlags = 0;

    if ((memoryType & MemoryType::MEMORY_TYPE_DEVICE_LOCAL) == MemoryType::MEMORY_TYPE_DEVICE_LOCAL)
    {
        memoryPropertyFlags |= VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    }

    if ((memoryType & MemoryType::MEMORY_TYPE_HOST_VISIBLE) == MemoryType::MEMORY_TYPE_HOST_VISIBLE)
    {
        memoryPropertyFlags |= VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    }

    if ((memoryType & MemoryType::MEMORY_TYPE_HOST_COHERENT) == MemoryType::MEMORY_TYPE_HOST_COHERENT)
    {
        memoryPropertyFlags |= VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    }

    if ((memoryType & MemoryType::MEMORY_TYPE_HOST_CACHED) == MemoryType::MEMORY_TYPE_HOST_CACHED)
    {
        memoryPropertyFlags |= VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    }

    if ((memoryType & MemoryType::MEMORY_TYPE_LAZILY_ALLOCATED) == MemoryType::MEMORY_TYPE_LAZILY_ALLOCATED)
    {
        memoryPropertyFlags |= VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT;
    }

    return memoryPropertyFlags;
}

static constexpr VkPipelineStageFlags ConvertPipelineStage(PipelineStage pipelineStage)
{
    VkPipelineStageFlags pipelineStageFlags = 0;

    if (!!(uint32_t(PipelineStage::TOP_OF_PIPE) & uint32_t(pipelineStage)))                     { pipelineStageFlags |= VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT; }
    if (!!(uint32_t(PipelineStage::DRAW_INDIRECT) & uint32_t(pipelineStage)))                   { pipelineStageFlags |= VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT; }
    if (!!(uint32_t(PipelineStage::VERTEX_INPUT) & uint32_t(pipelineStage)))                    { pipelineStageFlags |= VK_PIPELINE_STAGE_VERTEX_INPUT_BIT; }
    if (!!(uint32_t(PipelineStage::VERTEX_SHADER) & uint32_t(pipelineStage)))                   { pipelineStageFlags |= VK_PIPELINE_STAGE_VERTEX_SHADER_BIT; }
    if (!!(uint32_t(PipelineStage::TESSELLATION_CONTROL_SHADER) & uint32_t(pipelineStage)))     { pipelineStageFlags |= VK_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER_BIT; }
    if (!!(uint32_t(PipelineStage::TESSELLATION_EVALUATION_SHADER) & uint32_t(pipelineStage)))  { pipelineStageFlags |= VK_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER_BIT; }
    if (!!(uint32_t(PipelineStage::GEOMETRY_SHADER) & uint32_t(pipelineStage)))                 { pipelineStageFlags |= VK_PIPELINE_STAGE_GEOMETRY_SHADER_BIT; }
    if (!!(uint32_t(PipelineStage::FRAGMENT_SHADER) & uint32_t(pipelineStage)))                 { pipelineStageFlags |= VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT; }
    if (!!(uint32_t(PipelineStage::EARLY_FRAGMENT_TESTS) & uint32_t(pipelineStage)))            { pipelineStageFlags |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT; }
    if (!!(uint32_t(PipelineStage::LATE_FRAGMENT_TESTS) & uint32_t(pipelineStage)))             { pipelineStageFlags |= VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT; }
    if (!!(uint32_t(PipelineStage::COLOR_ATTACHMENT_OUTPUT) & uint32_t(pipelineStage)))         { pipelineStageFlags |= VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; }
    if (!!(uint32_t(PipelineStage::COMPUTE_SHADER) & uint32_t(pipelineStage)))                  { pipelineStageFlags |= VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT; }
    if (!!(uint32_t(PipelineStage::TRANSFER) & uint32_t(pipelineStage)))                        { pipelineStageFlags |= VK_PIPELINE_STAGE_TRANSFER_BIT; }
    if (!!(uint32_t(PipelineStage::BOTTOM_OF_PIPE) & uint32_t(pipelineStage)))                  { pipelineStageFlags |= VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT; }
    if (!!(uint32_t(PipelineStage::HOST) & uint32_t(pipelineStage)))                            { pipelineStageFlags |= VK_PIPELINE_STAGE_HOST_BIT; }
    if (!!(uint32_t(PipelineStage::ALL_GRAPHICS) & uint32_t(pipelineStage)))                    { pipelineStageFlags |= VK_PIPELINE_STAGE_ALL_GRAPHICS_BIT; }
    if (!!(uint32_t(PipelineStage::ALL_COMMANDS) & uint32_t(pipelineStage)))                    { pipelineStageFlags |= VK_PIPELINE_STAGE_ALL_COMMANDS_BIT; }

    return pipelineStageFlags;
}

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANRENDERBACKEND_HPP
