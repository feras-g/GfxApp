#ifndef GFXAPP_CORE_INCLUDE_SHADERINCLUDE_LIGHT_HPP
#define GFXAPP_CORE_INCLUDE_SHADERINCLUDE_LIGHT_HPP

#include "ShaderBaseTypes.hpp"

#define LIGHT_TYPE_DIRECTIONAL 0
#define LIGHT_TYPE_SPOTLIGHT 1
#define LIGHT_TYPE_POINTLIGHT 2

struct Light
{
	int type;
	float3 color;
	/* -- 16 bytes -- */
	float3 direction;
	float radius;
	/* -- 16 bytes -- */
	float3 position;
	float innerConeAngle;	// Cosine of the angle of full light intensity of the spot light
	/* -- 16 bytes -- */
	float outerConeAngle;	
	float3 unused;
};

#endif  // GFXAPP_CORE_INCLUDE_SHADERINCLUDE_LIGHT_HPP
