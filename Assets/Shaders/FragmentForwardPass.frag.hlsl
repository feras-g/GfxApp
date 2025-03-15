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
    float3 emissiveFactor;
    int normalTexId;
    float4 baseColorFactor;
    // bool doubleSided;
    // bool unlit;
    // float emissiveFactor[3];
    // float emissiveStrength;
};

StructuredBuffer<Material> sceneMaterials : register(t0, space2);

struct PushConstants
{
    float4x4 worldMatrix;
    float4 debugColor;
    uint materialId;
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
    const Material mat = sceneMaterials[pc.materialId];
    const float4 albedo = mat.baseColorTexId == -1 ? mat.baseColorFactor : SampleMaterial(mat.baseColorTexId, input.TexCoord) * mat.baseColorFactor;

    if (albedo.w < 0.9) discard;

	const float3 lightDir = float3(0.0f, -1.0f, 0.0f); // light direction
    const float3 lightColor = float3(0.7f, 0.7f, 0.7f);  // light emission
    const float3 N = normalize(input.Normal.xyz);

	const float cosTheta = max(0.0f, dot(normalize(input.Normal.xyz), -lightDir));
    const float3 emissive = mat.emissiveTexId == -1 ? mat.emissiveFactor : SampleMaterial(mat.emissiveTexId, input.TexCoord).rgb * mat.emissiveFactor;
    const float3 normal = mat.normalTexId == -1 ? float3(0.0, 1.0, 0.0) : SampleMaterial(mat.normalTexId, input.TexCoord).rgb;

    const float brdf = 1.0f / PI;
    float3 color = albedo.rgb * brdf * lightColor * cosTheta;
    color += emissive;

	return float4(color, 1.0f);
}