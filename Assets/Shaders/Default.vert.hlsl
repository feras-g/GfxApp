#define kMaxInstancesPerMesh 262144

struct VSInput
{
	[[vk::location(0)]] float4 Pos : POSITION0;
	[[vk::location(1)]] float4 Normal : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
	uint instanceId : SV_InstanceID;
};

struct FrameInfo
{
    float4x4 viewProjection;
    float4x4 viewInv;
    float4x4 projectionInv;
	float dt;
};

struct InstanceInfo
{
	float4x4 model;
};

cbuffer frameInfo : register(b0, space0) { FrameInfo frameInfo; }
StructuredBuffer<InstanceInfo> instanceBuffer : register(t0, space1);

struct VSOutput
{
	float4 Pos : SV_POSITION;
	[[vk::location(0)]] float4 Normal : NORMAL0;
	[[vk::location(1)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(2)]] float4 PosWS : POSITION0;
};

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;
	output.Pos = mul(frameInfo.viewProjection, mul(instanceBuffer[input.instanceId].model, float4(input.Pos.xyz, 1.0)));
	output.Normal = input.Normal;
	output.TexCoord = input.TexCoord;
	output.PosWS = mul(instanceBuffer[input.instanceId].model, float4(input.Pos.xyz, 1.0));
	return output;
}