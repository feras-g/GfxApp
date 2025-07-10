#pragma once

#include "ShaderBaseTypes.h"

struct FrameInfo
{
    /* -- 64 bytes -- */
    FLOAT4X4 viewProjection;
    /* -- 64 bytes -- */
    FLOAT4X4 viewInv;
    /* -- 64 bytes -- */
    FLOAT4X4 projectionInv;
    /* -- 64 bytes -- */
	FLOAT timeSeconds;
    FLOAT3 cameraPosWS;
};