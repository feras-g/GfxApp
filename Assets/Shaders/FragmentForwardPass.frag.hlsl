#include "Material.h"

#define MESH_DESCRIPTOR_SET_INDEX space1

struct PSInput
{
	[[vk::location(0)]] float3 PosWS : POSITION0;
	[[vk::location(1)]] float3 NormalWS : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
};

StructuredBuffer<Material> sceneMaterials : register(t1, MESH_DESCRIPTOR_SET_INDEX);

struct PushConstants
{
    float4x4 worldMatrix;
    float4 debugColor;
    uint materialId;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;

/* Descriptor array of combined image samplers */
Texture2D sceneTextures[]  : register(t2, MESH_DESCRIPTOR_SET_INDEX);
SamplerState sceneTextureSamplers[]  : register(t2, MESH_DESCRIPTOR_SET_INDEX);

float4 SampleMaterial(int textureId, float2 texCoord)
{
    return sceneTextures[textureId].Sample(sceneTextureSamplers[pc.materialId], texCoord);
}

static const float PI = 3.14159265359;

float4 main(PSInput input) : SV_TARGET
{
    Material mat = sceneMaterials[pc.materialId];
    float4 albedo = mat.baseColorTexId == -1 ? mat.baseColorFactor : SampleMaterial(mat.baseColorTexId, input.TexCoord) * mat.baseColorFactor;

	float3 lightDir = float3(0.0f, -1.0f, 0.0f); // light direction
    float3 lightColor = float3(0.7f, 0.7f, 0.7f);  // light emission
    float3 N = normalize(input.NormalWS.xyz);

	float cosTheta = max(0.0f, dot(N, -lightDir));
    float3 emissive = mat.emissiveTexId == -1 ? mat.emissiveFactor : SampleMaterial(mat.emissiveTexId, input.TexCoord).rgb * mat.emissiveFactor;
    float3 normal = mat.normalTexId == -1 ? float3(0.0, 1.0, 0.0) : SampleMaterial(mat.normalTexId, input.TexCoord).rgb;

    float brdf = 1.0f / PI;
    float3 color = albedo.rgb * brdf * lightColor * cosTheta;
    color += emissive;

	return float4(color, 1.0f);
}