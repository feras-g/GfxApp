#pragma once

#include "ShaderBaseTypes.h"

#define LIGHT_TYPE_DIRECTIONAL 0
#define LIGHT_TYPE_SPOTLIGHT 1
#define LIGHT_TYPE_POINTLIGHT 2

struct Light
{
	float3 direction;
	float radius;
	/* -- 16 bytes -- */
	float3 color;
	int type;
	/* -- 16 bytes -- */
	float3 position;
	float innerConeAngle;	// Cosine of the angle of full light intensity of the spot light
	/* -- 16 bytes -- */
	float outerConeAngle;	
	float3 unused;
};
