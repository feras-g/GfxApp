#pragma once

#define INT int
#define UINT uint

#ifdef __cplusplus
#include <glm/glm.hpp>
using namespace glm;

#define INT2 ivec2
#define INT3 ivec3
#define UINT2 uvec2
#define UINT3 uvec3

#define FLOAT float
#define FLOAT2 vec2
#define FLOAT3 vec3
#define FLOAT4 vec4

#define FLOAT3X3 mat3
#define FLOAT4X4 mat4

#else

#define INT2 int2
#define INT3 int3
#define UINT2 uint2
#define UINT3 uint3

#define FLOAT float
#define FLOAT2 float2
#define FLOAT3 float3
#define FLOAT4 float4

#define FLOAT3X3 float3x3
#define FLOAT4X4 float4x4

#endif // __cplusplus
