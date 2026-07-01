#ifndef GFXAPP_CORE_INCLUDE_SHADERINCLUDE_SUBMESH_HPP
#define GFXAPP_CORE_INCLUDE_SHADERINCLUDE_SUBMESH_HPP

#include "ShaderBaseTypes.hpp"

struct SubMeshInfo
{
    float4x4 worldMatrix;
    float3 debugColor;
    uint materialID;
};

#endif  // GFXAPP_CORE_INCLUDE_SHADERINCLUDE_SUBMESH_HPP
