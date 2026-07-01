#ifndef GFXAPP_CORE_INCLUDE_SHADERINCLUDE_FRAMEDATA_HPP
#define GFXAPP_CORE_INCLUDE_SHADERINCLUDE_FRAMEDATA_HPP

#include "ShaderBaseTypes.hpp"

/* Data that is uniform in a given frame (camera, time) */
struct FrameData
{
	/* -- 64 bytes -- */
	float4x4 viewProjection;
	/* -- 64 bytes -- */
	float4x4 viewInv;
	/* -- 64 bytes -- */
	float4x4 projectionInv;
	/* -- 64 bytes -- */
	float timeSeconds;
	float3 cameraPosWS;
};

#endif  // GFXAPP_CORE_INCLUDE_SHADERINCLUDE_FRAMEDATA_HPP
