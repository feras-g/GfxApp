/* https://github.com/microsoft/DirectXShaderCompiler/wiki/Vulkan-combined-image-sampler-type */

struct PSInput
{
	[[vk::location(0)]] float4 Normal : NORMAL0;
	[[vk::location(1)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(2)]] float4 PosWS : POSITION0;
};

struct Material
{
    uint16_t baseColorTexId;
    uint16_t metallicRoughnessTexId;
    uint16_t roughnessTexId;
    uint16_t emissiveTexId;
    uint16_t normalTexId;
    bool doubleSided;
    bool unlit;
    float emissiveColor[3];
    float emissiveStrength;
};

StructuredBuffer<Material> sceneMaterials : register(t0, space2);

// struct PushData 
// {
//     uint16_t materialId;
// };

// [[vk::push_constant]]
// cbuffer 
// {
//     PushData pushData;
// };

/* Descriptor array of combined image samplers */
Texture2D sceneTextures[]  : register(t1, space2);  
SamplerState sceneTextureSamplers[]  : register(t1, space2);

float4 main(PSInput input) : SV_TARGET
{
    
	float3 L = float3(0, -1, 0);
	float d = max(0.0f, dot(input.Normal.xyz, -L));
	return float4(d,d,d,1.0f);
}