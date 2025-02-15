// #include "LightDefinitions.h"

struct PSInput
{
	[[vk::location(0)]] float3 PosWS : POSITION0;
	[[vk::location(1)]] float3 Normal : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
};

struct Material
{
    int baseColorTexId;
    int metallicRoughnessTexId;
    int roughnessTexId;
    int emissiveTexId;
    int normalTexId;
    // bool doubleSided;
    // bool unlit;
    // float emissiveColor[3];
    // float emissiveStrength;
};

StructuredBuffer<Material> sceneMaterials : register(t0, space2);

struct PushConstants
{
    float4x4 worldMatrix;
    float4 debugColor;
    uint32_t materialId;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;

/* Descriptor array of combined image samplers */
Texture2D sceneTextures[]  : register(t1, space2);
SamplerState sceneTextureSamplers[]  : register(t1, space2);

float4 SampleMaterial(int textureId, float2 texCoord)
{
    return sceneTextures[textureId].Sample(sceneTextureSamplers[pc.materialId], texCoord);
}

static const float PI = 3.14159265359;

float4 main(PSInput input) : SV_TARGET
{
	const float3 L = float3(0.25f, -1.0f, 0.0f); // light direction
    const float3 C = float3(0.7f, 0.7f, 0.7f);  // light emission

	float cosTheta = max(0.0f, dot(normalize(input.Normal.xyz), -L));
    const float fr = 1.0f / PI;
    const float3 albedo = sceneMaterials[pc.materialId].baseColorTexId == -1 ? float3(0.0f, 0.0f, 0.0f) : SampleMaterial(sceneMaterials[pc.materialId].baseColorTexId, input.TexCoord).rgb;
    const float3 emissive = sceneMaterials[pc.materialId].emissiveTexId == -1 ? float3(0.0f, 0.0f, 0.0f) : SampleMaterial(sceneMaterials[pc.materialId].emissiveTexId, input.TexCoord).rgb;

	return float4(albedo, 1.0f);
}