#pragma once

/* 
	This file contains cross-API pipeline state descriptions with comparisons between D3D12 and Vulkan structs where possible 
*/

#include <vector>
#include <span>

// ========================================================================================================

/*
*   RASTERIZATION STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineRasterizationStateCreateInfo.html
*	----------------------------------------------------------------------------------------------
*    typedef struct VkPipelineRasterizationStateCreateInfo {
*       VkStructureType                            sType;
*       const void*                                pNext;
*       VkPipelineRasterizationStateCreateFlags    flags;
*       VkBool32                                   depthClampEnable;
*       VkBool32                                   rasterizerDiscardEnable;
*       VkPolygonMode                              polygonMode;
*       VkCullModeFlags                            cullMode;
*       VkFrontFace                                frontFace;
*       VkBool32                                   depthBiasEnable;
*       float                                      depthBiasConstantFactor;
*       float                                      depthBiasClamp;
*       float                                      depthBiasSlopeFactor;
*       float                                      lineWidth;
*   } VkPipelineRasterizationStateCreateInfo;
*
*
*	----------------------------------------------------------------------------------------------
*	D3D12 : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_rasterizer_desc
*	----------------------------------------------------------------------------------------------
*
*    typedef struct D3D12_RASTERIZER_DESC {
*      D3D12_FILL_MODE                       FillMode;
*      D3D12_CULL_MODE                       CullMode;
*      BOOL                                  FrontCounterClockwise;
*      INT                                   DepthBias;
*      FLOAT                                 DepthBiasClamp;
*      FLOAT                                 SlopeScaledDepthBias;
*      BOOL                                  DepthClipEnable;
*      BOOL                                  MultisampleEnable;
*      BOOL                                  AntialiasedLineEnable;
*      UINT                                  ForcedSampleCount;
*      D3D12_CONSERVATIVE_RASTERIZATION_MODE ConservativeRaster;
*    } D3D12_RASTERIZER_DESC;
*
*	 Default values:
*
*	 FillMode	D3D12_FILL_MODE_SOLID
*	 CullMode	D3D12_CULL_MODE_BACK
*	 FrontCounterClockwise	FALSE
*	 DepthBias	0
*	 DepthBiasClamp	0.0f
*	 SlopeScaledDepthBias	0.0f
*	 DepthClipEnable	TRUE
*	 MultisampleEnable	FALSE
*	 AntialiasedLineEnable	FALSE
*	 ForcedSampleCount	0
*	 ConservativeRaster	D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF
*
*/

struct RasterizationStateDesc
{
	PolygonMode polygonMode = PolygonMode::FILL;
	CullMode cullMode = CullMode::BACK;
	FrontFace frontFace = FrontFace::COUNTER_CLOCKWISE;
	float depthBias = 0.0f;
	float depthBiasClamp = 0.0f;
	float depthBiasSlopeFactor = 0.0f;
};

// ========================================================================================================

/*
*   DEPTH STENCIl STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineDepthStencilStateCreateInfo.html
*	----------------------------------------------------------------------------------------------
*	// Provided by VK_VERSION_1_0
*	typedef struct VkPipelineDepthStencilStateCreateInfo {
*		VkStructureType                           sType;
*		const void*                               pNext;
*		VkPipelineDepthStencilStateCreateFlags    flags;
*		VkBool32                                  depthTestEnable;
*		VkBool32                                  depthWriteEnable;
*		VkCompareOp                               depthCompareOp;
*		VkBool32                                  depthBoundsTestEnable;
*		VkBool32                                  stencilTestEnable;
*		VkStencilOpState                          front;
*		VkStencilOpState                          back;
*		float                                     minDepthBounds;
*		float                                     maxDepthBounds;
*	} VkPipelineDepthStencilStateCreateInfo;
*
*
*	----------------------------------------------------------------------------------------------
*	D3D12 : https://learn.microsoft.com/fr-fr/windows/win32/api/d3d12/ns-d3d12-d3d12_depth_stencil_desc
*	----------------------------------------------------------------------------------------------
*
*    typedef struct D3D12_DEPTH_STENCIL_DESC {
*      BOOL                       DepthEnable;
*      D3D12_DEPTH_WRITE_MASK     DepthWriteMask;
*      D3D12_COMPARISON_FUNC      DepthFunc;
*      BOOL                       StencilEnable;
*      UINT8                      StencilReadMask;
*      UINT8                      StencilWriteMask;
*      D3D12_DEPTH_STENCILOP_DESC FrontFace;
*      D3D12_DEPTH_STENCILOP_DESC BackFace;
*    } D3D12_DEPTH_STENCIL_DESC;
*
*	 Default values:
*
*	 DepthEnable					TRUE
*	 DepthWriteMask					D3D12_DEPTH_WRITE_MASK_ALL
*	 DepthFunc						D3D12_COMPARISON_FUNC_LESS
*	 StencilEnable					FALSE
*	 StencilReadMask				D3D12_DEFAULT_STENCIL_READ_MASK
*	 StencilWriteMask				D3D12_DEFAULT_STENCIL_WRITE_MASK
*	 FrontFace.StencilFailOp		D3D12_STENCIL_OP_KEEP
*	 BackFace.StencilFailOp			D3D12_STENCIL_OP_KEEP
*	 
*	 FrontFace.StencilDepthFailOp	D3D12_STENCIL_OP_KEEP
*	 BackFace.StencilDepthFailOp	D3D12_STENCIL_OP_KEEP
*	 
*	 FrontFace.StencilPassOp		D3D12_STENCIL_OP_KEEP
*	 BackFace.StencilPassOp			D3D12_STENCIL_OP_KEEP
*	 
*	 FrontFace.StencilFunc			D3D12_COMPARISON_FUNC_ALWAYS
*	 BackFace.StencilFunc			D3D12_COMPARISON_FUNC_ALWAYS
*/

static constexpr uint32_t DEFAULT_STENCIL_READ_MASK = 0xFF;
static constexpr uint32_t DEFAULT_STENCIL_WRITE_MASK = 0xFF;
static constexpr uint32_t DEFAULT_STENCIL_REFERENCE_VALUE = 0xFF;

struct StencilOpState
{
	StencilOp stencilFailOp = StencilOp::KEEP;	// Action performed on samples failing the stencil test
	StencilOp stencilPassOp = StencilOp::KEEP;    // Action performed on samples passing both depth AND stencil test
	StencilOp depthFailOp = StencilOp::KEEP;		// Action performed on samples passing stencil test BUT failing depth test
	CompareOp stencilCompareOp = CompareOp::ALWAYS;
	uint32_t stencilReadMask = DEFAULT_STENCIL_READ_MASK;
	uint32_t stencilWriteMask = DEFAULT_STENCIL_WRITE_MASK;
	uint32_t stencilReference = DEFAULT_STENCIL_REFERENCE_VALUE;
};

struct DepthStencilStateDesc
{
	bool enableDepthTest = true;
	bool enableDepthWrite = true;
	bool enableStencilTest = false;
	bool enableDepthBoundsTest = true;
	CompareOp depthCompareOp = CompareOp::LESS;

	StencilOpState frontFace =
	{ 
		.stencilFailOp = StencilOp::KEEP, .stencilPassOp = StencilOp::KEEP, .depthFailOp = StencilOp::KEEP, 
		.stencilCompareOp = CompareOp::ALWAYS, .stencilReadMask = DEFAULT_STENCIL_READ_MASK, .stencilWriteMask = DEFAULT_STENCIL_WRITE_MASK,
		.stencilReference = DEFAULT_STENCIL_REFERENCE_VALUE
	};

	StencilOpState backFace =
	{ 
		.stencilFailOp = StencilOp::KEEP, .stencilPassOp = StencilOp::KEEP, .depthFailOp = StencilOp::KEEP, 
		.stencilCompareOp = CompareOp::ALWAYS, .stencilReadMask = DEFAULT_STENCIL_READ_MASK, .stencilWriteMask = DEFAULT_STENCIL_WRITE_MASK,
		.stencilReference = DEFAULT_STENCIL_REFERENCE_VALUE
	};
};

// ========================================================================================================

/*
*   INPUT ASSEMBLY STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineInputAssemblyStateCreateInfo.html
*	----------------------------------------------------------------------------------------------
*   // Provided by VK_VERSION_1_0
*   typedef struct VkPipelineInputAssemblyStateCreateInfo {
*   	VkStructureType                            sType;
*   	const void*                                pNext;
*   	VkPipelineInputAssemblyStateCreateFlags    flags;
*   	VkPrimitiveTopology                        topology;
*   	VkBool32                                   primitiveRestartEnable;
*   } VkPipelineInputAssemblyStateCreateInfo;
*
*	----------------------------------------------------------------------------------------------
*	D3D12 : No 1:1 equivalent, just a type for the primitive topology
*	https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ne-d3d12-d3d12_primitive_topology_type
*	----------------------------------------------------------------------------------------------
*
*	typedef enum D3D12_PRIMITIVE_TOPOLOGY_TYPE {
*	  D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED = 0,
*	  D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT = 1,
*	  D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE = 2,
*	  D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE = 3,
*	  D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH = 4
*	};
*/

// ========================================================================================================

/*
*   VIEWPORT STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineViewportStateCreateInfo.html
*	Can (and should) also be set dynamically by specifying VK_DYNAMIC_STATE_VIEWPORT and VK_DYNAMIC_STATE_SCISSOR and
*   using vkCmdSetViewport / vkCmdSetScissor
*	----------------------------------------------------------------------------------------------
*   // Provided by VK_VERSION_1_0
*   typedef struct VkPipelineInputAssemblyStateCreateInfo {
*   	VkStructureType                            sType;
*   	const void*                                pNext;
*   	VkPipelineInputAssemblyStateCreateFlags    flags;
*   	VkPrimitiveTopology                        topology;
*   	VkBool32                                   primitiveRestartEnable;
*   } VkPipelineInputAssemblyStateCreateInfo;
*
*	----------------------------------------------------------------------------------------------
*	D3D12 : Entirely set dynamically with commands (RSSetViewports, RSSetScissorRects)
*	----------------------------------------------------------------------------------------------
*
*/

// ========================================================================================================

/*
*   COLOR BLEND STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineColorBlendAttachmentState.html
*	----------------------------------------------------------------------------------------------
*   // Provided by VK_VERSION_1_0
*   typedef struct VkPipelineColorBlendAttachmentState {
*   	VkBool32                 blendEnable;
*   	VkBlendFactor            srcColorBlendFactor;
*   	VkBlendFactor            dstColorBlendFactor;
*   	VkBlendOp                colorBlendOp;
*   	VkBlendFactor            srcAlphaBlendFactor;
*   	VkBlendFactor            dstAlphaBlendFactor;
*   	VkBlendOp                alphaBlendOp;
*   	VkColorComponentFlags    colorWriteMask;
*   } VkPipelineColorBlendAttachmentState;
*
*	----------------------------------------------------------------------------------------------
*	D3D12 : https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_render_target_blend_desc
*	----------------------------------------------------------------------------------------------
*   typedef struct D3D12_RENDER_TARGET_BLEND_DESC {
*     BOOL           BlendEnable;
*     BOOL           LogicOpEnable;
*     D3D12_BLEND    SrcBlend;
*     D3D12_BLEND    DestBlend;
*     D3D12_BLEND_OP BlendOp;
*     D3D12_BLEND    SrcBlendAlpha;
*     D3D12_BLEND    DestBlendAlpha;
*     D3D12_BLEND_OP BlendOpAlpha;
*     D3D12_LOGIC_OP LogicOp;
*     UINT8          RenderTargetWriteMask;
*   } D3D12_RENDER_TARGET_BLEND_DESC;
* 
*	Default value:
* 
*	BlendEnable				FALSE
*	LogicOpEnable			FALSE
*	SrcBlend				D3D12_BLEND_ONE
*	DestBlend				D3D12_BLEND_ZERO
*	BlendOp					D3D12_BLEND_OP_ADD
*	SrcBlendAlpha			D3D12_BLEND_ONE
*	DestBlendAlpha			D3D12_BLEND_ZERO
*	BlendOpAlpha			D3D12_BLEND_OP_ADD
*	LogicOp					D3D12_LOGIC_OP_NOOP
*	RenderTargetWriteMask	D3D12_COLOR_WRITE_ENABLE_ALL
* 
*/

struct ColorBlendAttachmentDesc
{
	bool enableBlend = false;

	BlendFactor srcColorBlendFactor = BlendFactor::ONE;
	BlendFactor dstColorBlendFactor = BlendFactor::ZERO;
	BlendOp colorBlendOp = BlendOp::ADD;

	BlendFactor srcAlphaBlendFactor = BlendFactor::ONE;
	BlendFactor dstAlphaBlendFactor = BlendFactor::ZERO;
	BlendOp alphaBlendOp = BlendOp::ADD;

	ColorComponent colorWriteMask = ColorComponent::COLOR_COMPONENT_ALL;
};

static constexpr int MAX_COLOR_ATTACHMENTS_RENDER_PASS = 8;

struct ColorBlendStateDesc
{
	bool enableLogicOp = false;
	LogicOp logicOp = LogicOp::NO_OP;
	std::array<ColorBlendAttachmentDesc, MAX_COLOR_ATTACHMENTS_RENDER_PASS> attachments = {};
};

// ========================================================================================================

/*
*   MULTISAMPLE STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPipelineColorBlendAttachmentState.html
*	----------------------------------------------------------------------------------------------
*	typedef struct VkPipelineMultisampleStateCreateInfo {
*		VkStructureType                          sType;
*		const void* pNext;
*		VkPipelineMultisampleStateCreateFlags    flags;
*		VkSampleCountFlagBits                    rasterizationSamples;
*		VkBool32                                 sampleShadingEnable;
*		float                                    minSampleShading;
*		const VkSampleMask* pSampleMask;
*		VkBool32                                 alphaToCoverageEnable;
*		VkBool32                                 alphaToOneEnable;
*	} VkPipelineMultisampleStateCreateInfo;
*
*	----------------------------------------------------------------------------------------------
*	D3D12 : 
*	https://learn.microsoft.com/fr-fr/windows/win32/api/d3d12/ns-d3d12-d3d12_graphics_pipeline_state_desc
*	https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ns-d3d12-d3d12_feature_data_multisample_quality_levels
*	----------------------------------------------------------------------------------------------
*
*
*/

struct MultisampleStateDesc
{
	bool enableAlphaToCoverage = false;
	uint32_t sampleMask = 0xFFFFFFFF;
	uint32_t rasterizationSampleCount = 1;
};

// ===========================================================================================================

enum class VertexInputRate
{
	PER_VERTEX = 0,
	PER_INSTANCE = 1
};

struct VertexInputBindingDesc
{
	uint32_t index = 0;
	uint32_t stride = 0;
	VertexInputRate inputRate = VertexInputRate::PER_VERTEX;
};

struct VertexInputAttributeDesc
{
	uint32_t bindingIndex = 0;
	uint32_t location = 0;
	uint32_t offset = 0;
	Format format = Format::NONE;
};

struct VertexInputStateDesc
{
	std::span<VertexInputBindingDesc> vertexBindings;
	std::span<VertexInputAttributeDesc> vertexAttributes;
};

// ===========================================================================================================

static constexpr int MAX_VIEWPORTS = 8;
static constexpr int MAX_SCISSORS = 8;

struct ViewportDesc
{
	float upperLeftX = 0.0f;
	float upperLeftY = 0.0f;
	float width = 0.0f;
	float height = 0.0f;
	float minDepth = 0.0f;
	float maxDepth = 1.0f;
};
