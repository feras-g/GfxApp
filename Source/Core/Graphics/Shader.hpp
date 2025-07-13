#pragma once

#include <Core/Graphics/GraphicsApiResource.hpp>
#include <Core/Graphics/GraphicsEnums.hpp>

static constexpr const char* defaultShaderEntryPointName = "main";

struct ShaderDesc
{
	ShaderStage stage;
	const char* shaderFilename = nullptr;
};

struct Shader : GraphicsApiResource
{
	ShaderDesc desc;
};

struct VertexShader : Shader
{
	VertexShader() { desc = { .stage = ShaderStage::SHADER_STAGE_VERTEX }; }
};

struct FragmentShader : Shader
{
	FragmentShader() { desc = { .stage = ShaderStage::SHADER_STAGE_FRAGMENT }; }
};

struct ComputeShader : Shader
{
	ComputeShader() { desc = { .stage = ShaderStage::SHADER_STAGE_COMPUTE }; }
};