#include "FrameData.h"
#include "Instance.h"
#include "SubMesh.h"
#include "Joint.h"

#define  FRAME_DESCRIPTOR_SET_INDEX space0
#define  MESH_DESCRIPTOR_SET_INDEX space1
#define  MESH_JOINTS_DESCRIPTOR_SET_INDEX space3

struct VSInput
{
	[[vk::location(0)]] float3 Pos : POSITION0;
	[[vk::location(1)]] float3 Normal : NORMAL0;
	[[vk::location(2)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(3)]] float4 Weights : BLENDWEIGHT0;
	[[vk::location(4)]] float4 JointIndices : BLENDINDICES0;
	uint instanceId : SV_InstanceID;
};

[[vk::push_constant]] ConstantBuffer<SubMeshInfo> pcSubMesh;

cbuffer frameData : register(b0, FRAME_DESCRIPTOR_SET_INDEX) { FrameData frameData; }
StructuredBuffer<InstanceInfo> instanceBuffer : register(t0, MESH_DESCRIPTOR_SET_INDEX);
StructuredBuffer<Joint> joints : register(t0, MESH_JOINTS_DESCRIPTOR_SET_INDEX);

struct VSOutput
{
	float4 PosCS : SV_POSITION;
	[[vk::location(0)]] float3 PosWS : POSITION0;
	[[vk::location(1)]] float3 CameraPosWS : POSITION1;
	[[vk::location(2)]] float3 NormalWS : NORMAL0;
	[[vk::location(3)]] float2 TexCoord : TEXCOORD0;
	[[vk::location(4)]] float4 TangentWS : TANGENT0;
};

VSOutput main(VSInput input)
{
	VSOutput output = (VSOutput)0;

	float4x4 worldMatrix = mul(pcSubMesh.worldMatrix, instanceBuffer[input.instanceId].model);

	float4x4 skinMat =
        input.Weights.x * joints[int(input.JointIndices.x)].matrix +
        input.Weights.y * joints[int(input.JointIndices.y)].matrix +
        input.Weights.z * joints[int(input.JointIndices.z)].matrix +
        input.Weights.w * joints[int(input.JointIndices.w)].matrix;

	output.PosCS = mul(frameData.viewProjection, mul(worldMatrix, mul(skinMat, float4(input.Pos.xyz, 1.0))));
	output.NormalWS = mul(worldMatrix, mul(skinMat, float4(input.Normal, 0.0))).xyz;
	output.TexCoord = input.TexCoord;
	output.TangentWS = float4(0.0, 0.0, 0.0, 0.0); // No normal mapping on skinned meshes yet
	output.PosWS = mul(worldMatrix, mul(skinMat, float4(input.Pos.xyz, 1.0))).xyz;
	return output;
}