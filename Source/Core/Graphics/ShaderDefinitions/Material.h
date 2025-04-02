#pragma once

#include "ShaderBaseTypes.h"

// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#reference-material-pbrmetallicroughness

/*
 *    Default values :
 * 
 *    INT baseColorTexId : 0 (fallback texture)
 *    INT metallicRoughnessTexId : -1
 *    INT roughnessTexId : -1
 *    INT emissiveTexId : -1
 *    FLOAT3 emissiveFactor : (0,0,0)   // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_material_emissivefactor
 *    INT normalTexId : -1
 *    FLOAT4 baseColorFactor : (1,1,1,1)
 */

#ifdef __cplusplus
struct Material
{
    INT baseColorTexId = -1;
    INT metallicRoughnessTexId = -1;
    INT roughnessTexId = -1;
    INT emissiveTexId = -1;
    /* -- 16 bytes -- */
    FLOAT3 emissiveFactor{ 0, 0, 0 };
    INT normalTexId = -1;
    /* -- 16 bytes -- */
    FLOAT4 baseColorFactor{ 1, 1, 1, 1 };
    /* -- 16 bytes -- */
};

#else

struct Material
{
    INT baseColorTexId;
    INT metallicRoughnessTexId;
    INT roughnessTexId;
    INT emissiveTexId;
    /* -- 16 bytes -- */
    FLOAT3 emissiveFactor;
    INT normalTexId;
    /* -- 16 bytes -- */
    FLOAT4 baseColorFactor;
    /* -- 16 bytes -- */
};

#endif // __cplusplus
