#include "Frame.h"
#include "Instance.h"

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

struct PushConstants
{
    float4x4 worldTransform;
    float4 debugColor;
    uint materialId;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;

cbuffer frameInfo : register(b0, FRAME_DESCRIPTOR_SET_INDEX) { FrameInfo frameInfo; }
StructuredBuffer<InstanceInfo> instanceBuffer : register(t0, MESH_DESCRIPTOR_SET_INDEX);

struct VSOutput
{
	float4 Pos : SV_POSITION;
	[[vk::location(0)]] float3 PosWS : POSITION0;
	[[vk::location(1)]] float3 NormalWS : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
};

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;

	float4x4 worldMatrix = mul(pc.worldTransform, instanceBuffer[input.instanceId].model);

	output.Pos = mul(frameInfo.viewProjection, mul(worldMatrix, float4(input.Pos.xyz, 1.0f)));
	output.PosWS = mul(worldMatrix, float4(input.Pos.xyz, 1.0f)).xyz;
	output.NormalWS = mul(worldMatrix, float4(input.Normal, 0.0f)).xyz;
	output.TexCoord = input.TexCoord;
	return output;
}