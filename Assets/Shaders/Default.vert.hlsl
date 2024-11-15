#define kMaxInstancesPerMesh 1024

struct VSInput
{
	[[vk::location(0)]] float4 Pos : POSITION0;
	[[vk::location(1)]] float4 Normal : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
	uint instanceId : SV_InstanceID;
};

struct CameraInfo
{
	float4x4 view;
	float4x4 projection;
};

struct MeshInfo
{
	float4x4 model;
};

cbuffer uboCameraInfo : register(b0, space0) { CameraInfo uboCameraInfo; }
StructuredBuffer<MeshInfo> uboMeshInfo : register(t0, space1);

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
	output.Pos = mul(uboCameraInfo.projection, mul(uboCameraInfo.view, mul(uboMeshInfo[input.instanceId].model, float4(input.Pos.xyz, 1.0))));
	output.Normal = input.Normal;
	output.TexCoord = input.TexCoord;
	output.PosWS = mul(uboMeshInfo[input.instanceId].model, float4(input.Pos.xyz, 1.0));
	return output;
}