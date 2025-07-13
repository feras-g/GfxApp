#pragma once

#include "ShaderBaseTypes.h"

struct FrameInfo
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