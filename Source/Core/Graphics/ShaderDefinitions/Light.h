#pragma once

#include "ShaderBaseTypes.h"

#define LIGHT_TYPE_DIRECTIONAL 0
#define LIGHT_TYPE_SPOTLIGHT 1
#define LIGHT_TYPE_POINTLIGHT 2

struct Light
{
	FLOAT3 direction;
	FLOAT radius;
	/* -- 16 bytes -- */
	FLOAT3 color;
	INT type;
	/* -- 16 bytes -- */
	FLOAT3 position;
	FLOAT innerConeAngle;	// Cosine of the angle of full light intensity of the spot light
	/* -- 16 bytes -- */
	FLOAT outerConeAngle;	
	FLOAT3 unused;
};
