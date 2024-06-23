#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/Graphics/Vulkan/CommonIncludes.h>

class VulkanRenderBackend : public RenderBackend
{
public:
    virtual bool init() final override;
    virtual void cleanup() final override;
    virtual bool createSwapchain(Swapchain* desc, WindowHandle window) final override;
    virtual bool createTexture(Texture& texture) final override;
    virtual CommandBuffer beginCommandBuffer(QueueFamily queueFamily) final override;
    virtual void submitCommandBuffer(QueueFamily queueFamily) final override;
    virtual void beginRenderPass(std::span<RenderPassAttachment> attachments) final override;
    virtual void beginRenderPassSwapchain() final override;
    virtual void endRenderPass() final override;
    virtual void waitForIdleGPU() final override;

    /* Draw commands */
    virtual void draw(uint32_t vertexCount, uint32_t firstVertex) final override;
    virtual void drawIndexed(uint32_t indexCount, uint32_t firstIndex) final override;
    virtual bool createGraphicsPipeline(GraphicsPipeline& graphicsPipeline, const RenderPassDesc& renderPass) final override;

    /* State commands */
    virtual void setViewports(uint32_t viewportCount, ViewportDesc viewportDescs[MAX_VIEWPORTS]) final override;
    virtual void setScissors(uint32_t scissorCount, Rect scissorDescs[MAX_SCISSORS]) final override;

    constexpr VulkanRenderDevice getRenderDevice() const { return m_renderDevice; }
	~VulkanRenderBackend() final override;
protected:

    /* Internal function creating a Vulkan swapchain
     * 
     * param[in,out] swapchainDesc The generic swapchain description
     * param[out]    swapchain     The vulkan swapchain to be created
     * param[in]     window        The handle to the window
     * 
     * return True if resource was created, False if not
     */
    bool createVulkanSwapchain(Swapchain* swapchainDesc, VulkanSwapchain* vkSwapchain, WindowHandle window);
    std::unique_ptr<VulkanSwapchain> m_swapchain;

    /*
     *  Internal common functions to acquire and present swapchain images
     */
    virtual void acquireNextSwapchainImage() final override;
    virtual void presentSwapchainImage() final override;
    bool m_isRenderingToSwapchain = false;

	/*
    * Holds the common objects related to a Vulkan context
    * i.e device, physical device, instance and queue objects
    */
    VulkanRenderDevice m_renderDevice;
    bool createVulkanRenderDevice();

	/*
     *	A Frame describes the set of rendering resources that the GPU and CPU can work on.
     */
	struct Frame
	{
		/* Stores the command buffers for each queue family */
        std::array<VkCommandBuffer, QueueFamily::COUNT> cmdBuffer = { VK_NULL_HANDLE };
        std::array<VkCommandPool, QueueFamily::COUNT> cmdPool = { VK_NULL_HANDLE };

		/* Signaled by vkAcquireNextImageKHR when a presentable image is acquired/available */
        VkSemaphore imageAcquiredSemaphore = VK_NULL_HANDLE;

        /* Signaled by vkQueueSubmit when submitted command buffer has completed execution */
        std::array<VkFence, QueueFamily::COUNT> cmdBufferCompletedExecutionFence = { VK_NULL_HANDLE };
        VkSemaphore queueSubmitSemaphore = VK_NULL_HANDLE;
	};

	/* 
     * Internal function creating the Vulkan resources needed by a frame
     */
    bool createVulkanFrames();
	std::array<Frame, RenderBackend::NUM_FRAMES_IN_FLIGHT> m_frames;
    constexpr Frame& getCurrentFrame() { return m_frames[m_frameIndex]; };

    /* Debug layer messenger */
#ifdef ENGINE_DEBUG_BUILD
    VkDebugUtilsMessengerEXT m_debugUtilsMessenger = VK_NULL_HANDLE;
#endif // ENGINE_DEBUG_BUILD

    /* Holds the handles of all created vulkan graphics resources */
    std::vector<std::unique_ptr<VulkanTexture>> m_textures;
    std::vector<std::unique_ptr<VulkanGraphicsPipeline>> graphicsPipelines;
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
    }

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

static constexpr VkImageType ConvertImageType(TextureDesc::Type imageType)
{
    switch (imageType)
    {
    case TextureDesc::Type::TEXTURE_1D:
        return VK_IMAGE_TYPE_1D;
    case TextureDesc::Type::TEXTURE_2D:
        return VK_IMAGE_TYPE_2D;
    case TextureDesc::Type::TEXTURE_3D:
        return VK_IMAGE_TYPE_3D;
    }

    return VK_IMAGE_TYPE_2D;
}

static constexpr VkAttachmentLoadOp ConvertLoadOp(RenderPassAttachment::LoadOp loadOp)
{
    switch (loadOp)
    {
    case RenderPassAttachment::LoadOp::LOAD:
        return VK_ATTACHMENT_LOAD_OP_LOAD;
    case RenderPassAttachment::LoadOp::CLEAR:
        return VK_ATTACHMENT_LOAD_OP_CLEAR;
    case RenderPassAttachment::LoadOp::DONT_CARE:
        return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    }

    return VK_ATTACHMENT_LOAD_OP_NONE_EXT;
}

static constexpr VkAttachmentStoreOp ConvertStoreOp(RenderPassAttachment::StoreOp storeOp)
{
    switch (storeOp)
    {
    case RenderPassAttachment::StoreOp::STORE:
        return VK_ATTACHMENT_STORE_OP_STORE;
    case RenderPassAttachment::StoreOp::DONT_CARE:
        return VK_ATTACHMENT_STORE_OP_DONT_CARE;
    }

    return VK_ATTACHMENT_STORE_OP_NONE;
}

static constexpr VkImageLayout ConvertImageLayout(ImageLayout imageLayout)
{
    switch (imageLayout)
    {
    case ImageLayout::COLOR_ATTACHMENT:
        return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    case ImageLayout::DEPTH_STENCIL_ATTACHMENT:
        return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    }

    return VK_IMAGE_LAYOUT_UNDEFINED;
}

static constexpr VkShaderStageFlagBits ConvertShaderStage(ShaderStage shaderStage)
{
    switch (shaderStage)
    {
    case ShaderStage::VERTEX:
        return VK_SHADER_STAGE_VERTEX_BIT;
    case ShaderStage::FRAGMENT:
        return VK_SHADER_STAGE_FRAGMENT_BIT;
    case ShaderStage::COMPUTE:
        return VK_SHADER_STAGE_COMPUTE_BIT;
    }

    return VK_SHADER_STAGE_VERTEX_BIT;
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

static constexpr VkPolygonMode ConvertFillMode(FillMode fillMode)
{
    switch (fillMode)
    {
    case FillMode::FILL:
        return VK_POLYGON_MODE_FILL;
    case FillMode::LINE:
        return VK_POLYGON_MODE_LINE;
    case FillMode::POINT:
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

#endif // ENGINE_PLATFORM_VULKAN