#pragma once

#include "RendererBase.hpp"

#include <Core/Graphics/RenderBackends/RenderBackend.h>

void RendererBase::CreateShaders(RenderBackend& renderBackend)
{
	m_StaticMeshVertexShader.debugName = "VertexStatic.vert.hlsl";
	m_StaticMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "VertexStatic.vert.hlsl" };
	renderBackend.CreateShader(m_StaticMeshVertexShader);

	m_SkinnedMeshVertexShader.debugName = "VertexSkinned.vert.hlsl";
	m_SkinnedMeshVertexShader.desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX, .shaderFilename = "VertexSkinned.vert.hlsl" };
	renderBackend.CreateShader(m_SkinnedMeshVertexShader);
}

void RendererBase::Render(RenderBackend& renderBackend, CommandBuffer cmdBuffer, const DescriptorSet& descriptorSet)
{

}
