// #include "LightDefinitions.h"

struct PSInput
{
	[[vk::location(0)]] float4 Normal : NORMAL0;
	[[vk::location(1)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(2)]] float4 PosWS : POSITION0;
};

float4 main(PSInput input) : SV_TARGET
{
	float3 L = float3(0, -1, 0);
	float d = max(0.0f, dot(input.Normal.xyz, -L));
	return float4(d, d , d , 1.0f);
}