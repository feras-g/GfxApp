#pragma once

#include "ShaderBaseTypes.h"

struct FrameInfo
{
    FLOAT4X4 viewProjection;
    FLOAT4X4 viewInv;
    FLOAT4X4 projectionInv;
	FLOAT dt;
};