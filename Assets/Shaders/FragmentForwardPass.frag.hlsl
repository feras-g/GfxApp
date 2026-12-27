#include "Material.h"
#include "SubMesh.h"
#include "Light.h"
#include "FrameData.h"
/* https://boksajak.github.io/files/CrashCourseBRDF.pdf */

#define  FRAME_DESCRIPTOR_SET_INDEX space0
#define  MESH_DESCRIPTOR_SET_INDEX space1
#define  LIGHTS_DESCRIPTOR_SET_INDEX space2

static const float PI = 3.14159265359;
static const float ONE_OVER_PI = 1 / PI;

struct PSInput
{
	[[vk::location(0)]] float3 PosWS : POSITION0;
	[[vk::location(1)]] float3 CameraPosWS : POSITION1;
	[[vk::location(2)]] float3 NormalWS : NORMAL0;
	[[vk::location(3)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(4)]] float4 TangentWS : TANGENT0;
};

StructuredBuffer<Material> sceneMaterials : register(t1, MESH_DESCRIPTOR_SET_INDEX);

[[vk::push_constant]] ConstantBuffer<SubMeshInfo> pcSubMesh;
cbuffer frameData : register(b0, FRAME_DESCRIPTOR_SET_INDEX) { FrameData frameData; }
/* Descriptor array of combined image samplers */
Texture2D sceneTextures[]  : register(t2, MESH_DESCRIPTOR_SET_INDEX);
SamplerState sceneTextureSamplers[]  : register(t2, MESH_DESCRIPTOR_SET_INDEX);

StructuredBuffer<Light> lights : register(t0, LIGHTS_DESCRIPTOR_SET_INDEX);
cbuffer lightsCount : register(b1, LIGHTS_DESCRIPTOR_SET_INDEX) { uint lightsCount; }

float4 SampleMaterial(int textureId, float2 texCoord)
{
    return sceneTextures[textureId].Sample(sceneTextureSamplers[pcSubMesh.materialID], texCoord);
}

/*
    Returns the world space normal at the shading point, perturbed by the normal map if there is one.
    Tangents come from the glTF file : xyz is the tangent, w the sign of the bitangent (0 if the mesh has no tangents).
*/
float3 GetShadingNormal(PSInput input, Material mat)
{
    float3 N = normalize(input.NormalWS);

    if (mat.normalTexId == -1 || input.TangentWS.w == 0.0)
    {
        return N;
    }

    // Interpolation can break the orthogonality between N and T, fix it before building the TBN basis
    float3 T = normalize(input.TangentWS.xyz - N * dot(N, input.TangentWS.xyz));
    float3 B = cross(N, T) * sign(input.TangentWS.w);

    float3 normalTS = SampleMaterial(mat.normalTexId, input.TexCoord).xyz * 2.0 - 1.0; // [0,1] -> [-1,1]

    return normalize(normalTS.x * T + normalTS.y * B + normalTS.z * N);
}

struct BRDFData
{
    float3 diffuseReflectance;
    float3 specularReflectance;
    float metalness;
    float roughness;

    float3 N; // Normal at shading point
    float3 L; // Normalized direction from shading point to light
    float3 V; // Normalized direction from shading point to viewer
    float3 R; // Normalized reflection at normal of view vector
    float NdotL;
    float RdotV;
};

float3 evalLambert(BRDFData data)
{
    return (data.diffuseReflectance * ONE_OVER_PI) * data.NdotL;
}

float3 evalPhong(BRDFData data)
{
    float shininess = 1;
    return data.specularReflectance * pow(data.RdotV, shininess);
}

float3 evalPointDirectionalLight(BRDFData brdfData, Light light)
{
    float3 diffuse  = evalLambert(brdfData);
    float3 specular = float3(0,0,0);//evalPhong(brdfData);
    return (diffuse + specular) * light.color;
}

float evalPointLightAttenuation(float3 pointLightPosWS, float radius, float3 fragPosWS)
{
    float d = length(fragPosWS - pointLightPosWS);

    return max( min( 1.0 - pow( d / radius, 4 ), 1 ), 0 ) / (d*d);
}

float3 evalSpotlight(BRDFData brdfData, Light spotlight)
{
    float3 diffuse  = evalLambert(brdfData);
    float3 specular =  float3(0,0,0);//evalPhong(brdfData);
    float3 color = float3(0,0,0);

    // float DdotL = dot(normalize(spotlight.direction), brdfData.L);

    // if (DdotL >= cos(spotlight.innerConeAngle))
    // {
    //     color += (diffuse + specular) * spotlight.color;
    // }
    
    // if (DdotL >= cos(spotlight.outerConeAngle) && DdotL < cos(spotlight.innerConeAngle))
    // {
    //     color += (diffuse + specular) * spotlight.color * pow(DdotL, 8);
    // }

    /* glTF */

    /* https://github.com/KhronosGroup/glTF/blob/main/extensions/2.0/Khronos/KHR_lights_punctual/README.md#inner-and-outer-cone-angles */

    // These two values can be calculated on the CPU and passed into the shader
    float lightAngleScale = 1.0f / max(0.001f, cos(spotlight.innerConeAngle) - cos(spotlight.outerConeAngle));
    float lightAngleOffset = -cos(spotlight.outerConeAngle) * lightAngleScale;

    // Then, in the shader:
    float cd = dot(normalize(spotlight.direction), brdfData.L);
    float angularAttenuation = saturate(cd * lightAngleScale + lightAngleOffset);
    angularAttenuation *= angularAttenuation;

    color = (diffuse + specular) * spotlight.color * angularAttenuation;

    return color;
}

float4 main(PSInput input) : SV_TARGET
{
    Material mat = sceneMaterials[pcSubMesh.materialID];
    float4 baseColor = mat.baseColorTexId == -1 ? mat.baseColorFactor : SampleMaterial(mat.baseColorTexId, input.TexCoord) * mat.baseColorFactor;
    float4 metallicRoughness = mat.metallicRoughnessTexId == -1 ? float4(0,0,0,0) : SampleMaterial(mat.metallicRoughnessTexId, input.TexCoord);
    float3 emissive = mat.emissiveTexId == -1 ? mat.emissiveFactor : SampleMaterial(mat.emissiveTexId, input.TexCoord).rgb * mat.emissiveFactor;

    BRDFData brdfData;
    brdfData.diffuseReflectance = baseColor.rgb;
    brdfData.specularReflectance = baseColor.rgb;
    brdfData.metalness = metallicRoughness.b;
    brdfData.roughness = metallicRoughness.g;
    brdfData.N = GetShadingNormal(input, mat);
    brdfData.V = normalize(input.CameraPosWS.xyz - input.PosWS.xyz);

    float3 color = float3(0,0,0);

    for (int i = 0; i < lightsCount; i++)
    {
        if (lights[i].type == LIGHT_TYPE_DIRECTIONAL)
        {
            brdfData.L = normalize(lights[i].direction);
        }
        else
        {
            brdfData.L = normalize(lights[i].position.xyz - input.PosWS.xyz);
        }

        brdfData.R = reflect(-brdfData.L, brdfData.N);
        brdfData.NdotL = max(0.00001f, dot(brdfData.N, brdfData.L));
        brdfData.RdotV = max(0.00001f, dot(brdfData.R, brdfData.V));

        if (lights[i].type == LIGHT_TYPE_POINTLIGHT)
        {
            color += evalPointDirectionalLight(brdfData, lights[i]) * evalPointLightAttenuation(lights[i].position, lights[i].radius, input.PosWS.xyz);
        }
        else if (lights[i].type == LIGHT_TYPE_DIRECTIONAL)
        {
            color += evalPointDirectionalLight(brdfData, lights[i]);
        }
        else if (lights[i].type == LIGHT_TYPE_SPOTLIGHT)
        {
            color += evalSpotlight(brdfData, lights[i]);
        }
    }

    color += emissive;

	return float4(color.rgb, 1.0f);
}