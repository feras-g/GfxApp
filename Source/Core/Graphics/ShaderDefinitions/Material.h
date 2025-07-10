#pragma once

#include "ShaderBaseTypes.h"

// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#reference-material-pbrmetallicroughness

#ifdef __cplusplus

// Defines how the alpha value is interpreted

struct AlphaCoverage
{
    enum Mode
    {
        ALPHA_MODE_OPAQUE, // The rendered output is fully opaque and any alpha value is ignored.
        ALPHA_MODE_MASK,   // The rendered output is either fully opaque or fully transparent depending on the alpha value and the specified alpha cutoff value
        ALPHA_MODE_BLEND,  // The rendered output is combined with the background using the “over” operator
    };

    float cutoff = 1.0f;
};

struct Material
{
    INT baseColorTexId = -1;
    INT metallicRoughnessTexId = -1;
    INT emissiveTexId = -1;                 // Green Channel : Roughness, Blue channel : Metalness 
                                            // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#metallic-roughness-material
    INT unused_0 = -1;
    /* -- 16 bytes -- */
    FLOAT3 emissiveFactor{ 0, 0, 0 };       // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_material_emissivefactor
    INT normalTexId = -1;
    /* -- 16 bytes -- */
    FLOAT4 baseColorFactor{ 1, 1, 1, 1 };
    /* -- 16 bytes -- */                    // https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_materials_clearcoat/README.md#clearcoat
    FLOAT clearcoatIntensityFactor = 0.0f;
    INT clearcoatIntensityTexId = -1;
    FLOAT clearcoatRoughnessFactor = 0.0f;
    INT clearcoatRoughnessTexId = -1;
    /* -- 16 bytes -- */
    INT clearcoatNormalTexId = -1;
    FLOAT3 unused_1;
};

#else

struct Material
{
    INT baseColorTexId;
    INT metallicRoughnessTexId;
    INT emissiveTexId;
    INT unused_0;
    /* -- 16 bytes -- */
    FLOAT3 emissiveFactor;
    INT normalTexId;
    /* -- 16 bytes -- */
    FLOAT4 baseColorFactor;
    /* -- 16 bytes -- */                    // https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_materials_clearcoat/README.md#clearcoat
    FLOAT clearcoatIntensityFactor;
    INT clearcoatIntensityTexId;
    FLOAT clearcoatRoughnessFactor;
    INT clearcoatRoughnessTexId;
    /* -- 16 bytes -- */
    INT clearcoatNormalTexId;
    FLOAT3 unused_1;
};

#endif // __cplusplus
