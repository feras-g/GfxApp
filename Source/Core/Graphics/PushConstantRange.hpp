#pragma once

#include <Core/Graphics/GraphicsEnums.hpp>

struct PushConstantRange
{
	uint32_t offset = 0;
	uint32_t size = 0;
	ShaderStage shaderStage;
};