#include "Frame.h"
#include "Instance.h"

#define  FRAME_DESCRIPTOR_SET_INDEX space0
#define  MESH_DESCRIPTOR_SET_INDEX space1
#define  MESH_JOINTS_DESCRIPTOR_SET_INDEX space2

struct VSInput
{
	[[vk::location(0)]] float3 Pos : POSITION0;
	[[vk::location(1)]] float3 Normal : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(3)]] float4 Weights : BLENDWEIGHT0;
	[[vk::location(4)]] float4 Joints : BLENDINDICES0;
	uint instanceId : SV_InstanceID;
};

struct PushConstants
{
    float4x4 worldMatrix;
    float4 debugColor;
    uint materialId;
};

[[vk::push_constant]] ConstantBuffer<PushConstants> pc;

struct Joint
{
	float4x4 mat;
};

cbuffer frameInfo : register(b0, FRAME_DESCRIPTOR_SET_INDEX) { FrameInfo frameInfo; }
StructuredBuffer<InstanceInfo> instanceBuffer : register(t0, MESH_DESCRIPTOR_SET_INDEX);
StructuredBuffer<Joint> joints : register(t0, MESH_JOINTS_DESCRIPTOR_SET_INDEX);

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

	float4x4 worldMatrix = mul(pc.worldMatrix, instanceBuffer[input.instanceId].model);

	float4x4 skinMat =
        input.Weights.x * joints[int(input.Joints.x)].mat +
        input.Weights.y * joints[int(input.Joints.y)].mat +
        input.Weights.z * joints[int(input.Joints.z)].mat +
        input.Weights.w * joints[int(input.Joints.w)].mat;

	output.Pos = mul(frameInfo.viewProjection, mul(worldMatrix, mul(skinMat, float4(input.Pos.xyz, 1.0))));
	output.NormalWS = input.Normal;
	output.TexCoord = input.TexCoord;
	output.PosWS = mul(worldMatrix, float4(input.Pos.xyz, 1.0)).xyz;
	return output;
}