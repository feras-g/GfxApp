#ifndef GFXAPP_CORE_INCLUDE_SHADERINCLUDE_MATERIAL_HPP
#define GFXAPP_CORE_INCLUDE_SHADERINCLUDE_MATERIAL_HPP

#include "ShaderBaseTypes.hpp"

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
    int baseColorTexId = -1;
    int metallicRoughnessTexId = -1;
    int emissiveTexId = -1;                 // Green Channel : Roughness, Blue channel : Metalness 
                                            // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#metallic-roughness-material
    int unused_0 = -1;
    /* -- 16 bytes -- */
    float3 emissiveFactor{ 0, 0, 0 };       // https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_material_emissivefactor
    int normalTexId = -1;
    /* -- 16 bytes -- */
    float4 baseColorFactor{ 1, 1, 1, 1 };
    /* -- 16 bytes -- */                    // https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_materials_clearcoat/README.md#clearcoat
    float clearcoatIntensityFactor = 0.0f;
    int clearcoatIntensityTexId = -1;
    float clearcoatRoughnessFactor = 0.0f;
    int clearcoatRoughnessTexId = -1;
    /* -- 16 bytes -- */
    int clearcoatNormalTexId = -1;
    float3 unused_1;
};

#else

struct Material
{
    int baseColorTexId;
    int metallicRoughnessTexId;
    int emissiveTexId;
    int unused_0;
    /* -- 16 bytes -- */
    float3 emissiveFactor;
    int normalTexId;
    /* -- 16 bytes -- */
    float4 baseColorFactor;
    /* -- 16 bytes -- */                    // https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_materials_clearcoat/README.md#clearcoat
    float clearcoatIntensityFactor;
    int clearcoatIntensityTexId;
    float clearcoatRoughnessFactor;
    int clearcoatRoughnessTexId;
    /* -- 16 bytes -- */
    int clearcoatNormalTexId;
    float3 unused_1;
};

#endif // __cplusplus

#endif  // GFXAPP_CORE_INCLUDE_SHADERINCLUDE_MATERIAL_HPP
