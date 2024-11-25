// #include "LightDefinitions.h"

struct PSInput
{
	[[vk::location(0)]] float4 Normal : NORMAL0;
	[[vk::location(1)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(2)]] float4 PosWS : POSITION0;
};

struct Material
{
    int16_t baseColorTexId;
    int16_t metallicRoughnessTexId;
    int16_t roughnessTexId;
    int16_t emissiveTexId;
    int16_t normalTexId;
    // bool doubleSided;
    // bool unlit;
    // float emissiveColor[3];
    // float emissiveStrength;
};

StructuredBuffer<Material> sceneMaterials : register(t0, space2);

struct PushConstants
{
    uint32_t materialId;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;

/* Descriptor array of combined image samplers */
Texture2D sceneTextures[]  : register(t1, space2);
SamplerState sceneTextureSamplers[]  : register(t1, space2);

float4 main(PSInput input) : SV_TARGET
{
    
	float3 L = float3(0.25f, -1.0f, 0.0f);
	float d = max(0.0f, dot(input.Normal.xyz, -L));

    float3 color = float3(1,0,1);

    if (sceneMaterials[pc.materialId].baseColorTexId != -1)
    {
        color = sceneTextures[sceneMaterials[pc.materialId].baseColorTexId].Sample(sceneTextureSamplers[pc.materialId], input.TexCoord).rgb;
    }

	return float4(d * color, 1.0f);
}