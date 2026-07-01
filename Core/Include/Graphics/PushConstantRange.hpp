#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_PUSHCONSTANTRANGE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_PUSHCONSTANTRANGE_HPP

#include <Graphics/GraphicsEnums.hpp>

struct PushConstantRange
{
	uint32_t offset = 0;
	uint32_t size = 0;
	ShaderStage shaderStage;
};

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_PUSHCONSTANTRANGE_HPP
