#define kMaxInstancesPerMesh 1024

struct VSInput
{
	[[vk::location(0)]] float4 Pos : POSITION0;
	[[vk::location(1)]] float2 UV : TEXCOORD0;
	uint instanceId : SV_InstanceID;
};

struct CameraInfo
{
	float4x4 view;
	float4x4 projection;
};

struct MeshInfo
{
	float4x4 model[kMaxInstancesPerMesh];
};

cbuffer uboCameraInfo : register(b0, space0) { CameraInfo uboCameraInfo; }
cbuffer uboMeshInfo : register(b1, space0) { MeshInfo uboMeshInfo; }

struct VSOutput
{
	float4 Pos : SV_POSITION;
	[[vk::location(0)]] float2 UV : TEXCOORD0;
};

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;
	output.Pos = mul(uboCameraInfo.projection, mul(uboCameraInfo.view, mul(uboMeshInfo.model[input.instanceId], float4(input.Pos.xyz, 1.0))));
	output.UV = input.UV;
	return output;
}