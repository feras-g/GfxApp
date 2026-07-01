#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_SHADER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_SHADER_HPP

#include <Graphics/GraphicsResource.hpp>
#include <Graphics/GraphicsEnums.hpp>

static constexpr const char* defaultShaderEntryPointName = "main";

struct ShaderDesc
{
	ShaderStage stage;
	const char* shaderFilename = nullptr;
};

struct Shader : GraphicsResource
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

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_SHADER_HPP
