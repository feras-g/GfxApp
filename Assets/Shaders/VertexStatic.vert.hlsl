#include "FrameData.hpp"
#include "MeshInstance.hpp"
#include "SubMesh.hpp"

#define kMaxInstancesPerMesh 32

#define  FRAME_DESCRIPTOR_SET_INDEX space0
#define  MESH_DESCRIPTOR_SET_INDEX space1

struct VSInput
{
	[[vk::location(0)]] float3 Pos : POSITION0;
	[[vk::location(1)]] float3 Normal : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
	uint instanceId : SV_InstanceID;
};

[[vk::push_constant]] ConstantBuffer<SubMeshInfo> pcSubMesh;

cbuffer frameData : register(b0, FRAME_DESCRIPTOR_SET_INDEX) { FrameData frameData; }
StructuredBuffer<PerInstanceData> instanceBuffer : register(t0, MESH_DESCRIPTOR_SET_INDEX);

struct VSOutput
{
	float4 PosCS : SV_POSITION;
	[[vk::location(0)]] float3 PosWS : POSITION0;
	[[vk::location(1)]] float3 CameraPosWS : POSITION1;
	[[vk::location(2)]] float3 NormalWS : NORMAL0;
	[[vk::location(3)]] float2 TexCoord : TEXCOORD0;
};

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;

	float4x4 worldMatrix = mul(pcSubMesh.worldMatrix, instanceBuffer[input.instanceId].model);

	output.PosWS = mul(worldMatrix, float4(input.Pos.xyz, 1.0f)).xyz;
	output.PosCS = mul(frameData.viewProjection, float4(output.PosWS, 1.0));
	output.CameraPosWS = frameData.cameraPosWS;
	output.NormalWS = mul(worldMatrix, float4(input.Normal, 0.0f)).xyz;
	output.TexCoord = input.TexCoord;
	return output;
}