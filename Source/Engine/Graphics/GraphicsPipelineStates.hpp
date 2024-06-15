#pragma once

/* This file contains cross-API (D3D12 - Vulkan) pipeline state descriptions */

/*
*   RASTERIZATION STATE
*	----------------------------------------------------------------------------------------------
*	Vulkan : https://registry.khronos.org/vulkan/specs/1.3-extensions/man/html/VkPolygonMode.html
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
*/

/*

 TODO:
	Vertex Input state
	Input Assembly state
	Tessellation state
	Viewport state
	Multisample state
	Depth/Stencil state
	Color blend state
	Dynamic state

 DONE:
	Rasterization state

 */

enum class FillMode
{
	FILL,
	LINE,
	POINT
};

enum class CullMode
{
	NONE,
	BACK,
	FRONT,
};

enum class FrontFace
{
	COUNTER_CLOCKWISE,
	CLOCKWISE
};

struct RasterizationStateDesc
{
	FillMode fillMode;
	CullMode cullMode;
	FrontFace frontFace;
	float depthBias;
	float depthBiasClamp;
	float depthBiasSlopeFactor;
};