#ifndef GFXAPP_CORE_INCLUDE_SHADERINCLUDE_SHADERBASETYPES_HPP
#define GFXAPP_CORE_INCLUDE_SHADERINCLUDE_SHADERBASETYPES_HPP

#ifdef __cplusplus
	#include <glm/glm.hpp>
	using namespace glm;

	#define uint uint
	#define int2 ivec2
	#define int3 ivec3
	#define uint2 uvec2
	#define uint3 uvec3

	#define float2 vec2
	#define float3 vec3
	#define float4 vec4

	#define float3x3 mat3
	#define float4x4 mat4
#endif

#endif  // GFXAPP_CORE_INCLUDE_SHADERINCLUDE_SHADERBASETYPES_HPP
