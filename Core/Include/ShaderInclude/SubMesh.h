#pragma once

#include "ShaderBaseTypes.h"

struct SubMeshInfo
{
    float4x4 worldMatrix;
    float3 debugColor;
    uint materialID;
};